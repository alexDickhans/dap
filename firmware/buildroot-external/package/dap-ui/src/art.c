#include "art.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* One frame, letterboxed into the WPS art box. ffmpeg is already
 * on the image. No picture, caller draws nothing.
 */
#define ART 160
#define ART_WAIT_MS 1200

static int ends_ppm(const char *path)
{
	size_t n = strlen(path);
	const char *p;

	if (n < 4)
		return 0;
	p = path + n - 4;
	return tolower((unsigned char)p[0]) == '.' &&
	       tolower((unsigned char)p[1]) == 'p' &&
	       tolower((unsigned char)p[2]) == 'p' &&
	       tolower((unsigned char)p[3]) == 'm';
}

static int load_ppm(const char *path, uint32_t **px, int *w, int *h)
{
	FILE *f;
	char mag[8];
	int width, height, maxv, c, i, n;
	unsigned char *raw;
	uint32_t *out;

	f = fopen(path, "rb");
	if (!f)
		return -1;
	if (!fgets(mag, sizeof mag, f) || strcmp(mag, "P6\n") != 0)
		goto bad;
	if (fscanf(f, "%d %d", &width, &height) != 2)
		goto bad;
	if (fscanf(f, "%d", &maxv) != 1)
		goto bad;
	if (maxv != 255 || width < 1 || height < 1 || width > 256 ||
	    height > 256)
		goto bad;
	c = fgetc(f);
	if (c != '\n' && c != ' ' && c != '\r')
		goto bad;
	n = width * height;
	raw = malloc((size_t)n * 3u);
	if (!raw)
		goto bad;
	if (fread(raw, 3, (size_t)n, f) != (size_t)n) {
		free(raw);
		goto bad;
	}
	fclose(f);
	out = malloc((size_t)n * sizeof *out);
	if (!out) {
		free(raw);
		return -1;
	}
	for (i = 0; i < n; i++) {
		out[i] = ((uint32_t)raw[i * 3] << 16) |
			 ((uint32_t)raw[i * 3 + 1] << 8) |
			 (uint32_t)raw[i * 3 + 2];
	}
	free(raw);
	*px = out;
	*w = width;
	*h = height;
	return 0;
bad:
	fclose(f);
	return -1;
}

static int elapsed_ms(const struct timespec *t0)
{
	struct timespec now;

	clock_gettime(CLOCK_MONOTONIC, &now);
	return (int)((now.tv_sec - t0->tv_sec) * 1000 +
		     (now.tv_nsec - t0->tv_nsec) / 1000000);
}

static void kill_child(pid_t pid)
{
	int st;
	pid_t r = waitpid(pid, &st, WNOHANG);

	if (r == pid || r < 0)
		return;
	kill(pid, SIGKILL);
	waitpid(pid, &st, 0);
}

/* 1 if ffmpeg exited 0. The child is reaped either way. */
static int child_ok(pid_t pid)
{
	int st, i;

	for (i = 0; i < 40; i++) {
		pid_t r = waitpid(pid, &st, WNOHANG);

		if (r == pid)
			return WIFEXITED(st) && WEXITSTATUS(st) == 0;
		if (r < 0)
			return 0;
		poll(NULL, 0, 10);
	}
	kill_child(pid);
	return 0;
}

static int ffmpeg_rgb(const char *in, uint32_t **px, int *w, int *h)
{
	int pfd[2];
	pid_t pid;
	int got = 0;
	int need = ART * ART * 3;
	unsigned char *buf;
	uint32_t *out;
	struct timespec t0;
	char *argv[] = {
		"ffmpeg", "-nostdin", "-v", "error", "-i", (char *)in,
		"-map", "0:v:0", "-frames:v", "1",
		"-vf",
		"scale=160:160:force_original_aspect_ratio=decrease,"
		"pad=160:160:(ow-iw)/2:(oh-ih)/2:black",
		"-f", "rawvideo", "-pix_fmt", "rgb24", "pipe:1",
		NULL
	};

	if (pipe(pfd) < 0)
		return -1;
	pid = fork();
	if (pid < 0) {
		close(pfd[0]);
		close(pfd[1]);
		return -1;
	}
	if (pid == 0) {
		int devnull = open("/dev/null", O_RDWR);

		if (devnull >= 0) {
			dup2(devnull, 0);
			dup2(devnull, 2);
			if (devnull > 2)
				close(devnull);
		}
		dup2(pfd[1], 1);
		close(pfd[0]);
		close(pfd[1]);
		execvp("ffmpeg", argv);
		_exit(127);
	}
	close(pfd[1]);
	buf = malloc((size_t)need);
	if (!buf) {
		close(pfd[0]);
		kill_child(pid);
		return -1;
	}
	clock_gettime(CLOCK_MONOTONIC, &t0);
	while (got < need) {
		struct pollfd p;
		int left = ART_WAIT_MS - elapsed_ms(&t0);
		int rc, n;

		if (left <= 0)
			break;
		p.fd = pfd[0];
		p.events = POLLIN;
		rc = poll(&p, 1, left);
		if (rc < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (rc == 0)
			break;
		n = (int)read(pfd[0], buf + got, (size_t)(need - got));
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (n == 0)
			break;
		got += n;
	}
	close(pfd[0]);
	if (got != need) {
		kill_child(pid);
		free(buf);
		return -1;
	}
	if (!child_ok(pid)) {
		free(buf);
		return -1;
	}
	out = malloc((size_t)ART * ART * sizeof *out);
	if (!out) {
		free(buf);
		return -1;
	}
	for (got = 0; got < ART * ART; got++) {
		unsigned char *p = buf + got * 3;

		out[got] = ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | p[2];
	}
	free(buf);
	*px = out;
	*w = ART;
	*h = ART;
	return 0;
}

static int folder_cover(const char *audio, uint32_t **px, int *w, int *h)
{
	static const char *names[] = { "cover.jpg", "folder.jpg", "cover.png" };
	char dir[320];
	char path[360];
	const char *slash;
	int n, i;

	slash = strrchr(audio, '/');
	if (!slash || slash == audio)
		return -1;
	n = (int)(slash - audio);
	if (n <= 0 || n >= (int)sizeof dir)
		return -1;
	memcpy(dir, audio, (size_t)n);
	dir[n] = '\0';
	for (i = 0; i < 3; i++) {
		snprintf(path, sizeof path, "%s/%s", dir, names[i]);
		if (access(path, R_OK) != 0)
			continue;
		if (ffmpeg_rgb(path, px, w, h) == 0)
			return 0;
	}
	return -1;
}

int dap_art_load(const char *path, uint32_t **px, int *w, int *h)
{
	if (!path || !px || !w || !h)
		return -1;
	*px = NULL;
	*w = 0;
	*h = 0;
	if (ends_ppm(path))
		return load_ppm(path, px, w, h);
	if (ffmpeg_rgb(path, px, w, h) == 0)
		return 0;
	return folder_cover(path, px, w, h);
}

static int key_is(const char *k, const char *want)
{
	while (*k && *want &&
	       tolower((unsigned char)*k) == tolower((unsigned char)*want)) {
		k++;
		want++;
	}
	return *k == '\0' && *want == '\0';
}

static void keep_tag(char *dst, int n, const char *val)
{
	if (dst[0] || !val || !val[0])
		return;
	snprintf(dst, (size_t)n, "%s", val);
}

static void parse_tags(char *buf, struct dap_tags *tags)
{
	char *line = buf;

	while (line && *line) {
		char *nl = strchr(line, '\n');
		char *eq;

		if (nl)
			*nl = '\0';
		eq = strchr(line, '=');
		if (eq) {
			*eq = '\0';
			if (key_is(line, "duration")) {
				double sec;

				if (tags->duration_ms <= 0 &&
				    sscanf(eq + 1, "%lf", &sec) == 1 && sec > 0.0)
					tags->duration_ms = (int)(sec * 1000.0 + 0.5);
			} else if (strncmp(line, "TAG:", 4) == 0) {
				const char *k = line + 4;
				const char *v = eq + 1;

				if (key_is(k, "title"))
					keep_tag(tags->title, (int)sizeof tags->title, v);
				else if (key_is(k, "artist"))
					keep_tag(tags->artist, (int)sizeof tags->artist, v);
				else if (key_is(k, "album"))
					keep_tag(tags->album, (int)sizeof tags->album, v);
			}
		}
		if (!nl)
			break;
		line = nl + 1;
	}
}

/* ffprobe format tags and the format length. 0 on exit 0. */
int dap_probe_tags(const char *path, struct dap_tags *tags)
{
	int pfd[2];
	pid_t pid;
	char buf[2048];
	int got = 0;
	struct timespec t0;
	char *argv[] = {
		"ffprobe", "-v", "error",
		"-show_entries",
		"format=duration:format_tags=title,artist,album:"
		"stream_tags=title,artist,album",
		"-of", "default=noprint_wrappers=1",
		(char *)path,
		NULL
	};

	if (!path || !path[0] || !tags)
		return -1;
	memset(tags, 0, sizeof *tags);
	if (pipe(pfd) < 0)
		return -1;
	pid = fork();
	if (pid < 0) {
		close(pfd[0]);
		close(pfd[1]);
		return -1;
	}
	if (pid == 0) {
		int devnull = open("/dev/null", O_RDWR);

		if (devnull >= 0) {
			dup2(devnull, 0);
			dup2(devnull, 2);
			if (devnull > 2)
				close(devnull);
		}
		dup2(pfd[1], 1);
		close(pfd[0]);
		close(pfd[1]);
		execvp("ffprobe", argv);
		_exit(127);
	}
	close(pfd[1]);
	clock_gettime(CLOCK_MONOTONIC, &t0);
	while (got < (int)sizeof buf - 1) {
		struct pollfd p;
		int left = ART_WAIT_MS - elapsed_ms(&t0);
		int n, rc;

		if (left <= 0)
			break;
		p.fd = pfd[0];
		p.events = POLLIN;
		rc = poll(&p, 1, left);
		if (rc < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (rc == 0)
			break;
		n = (int)read(pfd[0], buf + got, sizeof buf - 1 - (size_t)got);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (n == 0)
			break;
		got += n;
	}
	close(pfd[0]);
	buf[got] = '\0';
	if (!child_ok(pid))
		return -1;
	parse_tags(buf, tags);
	return 0;
}
