#include "ui.h"
#include "art.h"
#include "draw.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

/* Demo library when /media/music is not a mount.
 * First title is the song. The other titles are placeholders.
 * Album is Why I Like the Robins. Artist is Hum.
 * A mounted exFAT card replaces this; pulling the card puts it back.
 * A card file's title, artist, album, and length come from ffprobe.
 * No title tag, and the line stays the filename without the extension.
 * Selecting that file runs dap-play. Cover comes from the file path.
 */
struct node {
	const char *list_name;
	const char *title;
	const char *artist;
	const char *album;
	int duration_ms;
	int is_dir;
	int parent;
	int child0;
	int nchild;
	const char *path;
};

static const int demo_kids[] = {
	1, 2,
	3, 4, 5,
	6, 7,
};

static const struct node demo_nodes[] = {
	{ "Music", NULL, NULL, NULL, 0, 1, -1, 0, 2, NULL },
	{ "Why I Like the Robins", NULL, NULL, NULL, 0, 1, 0, 2, 3, NULL },
	{ "South Room", NULL, NULL, NULL, 0, 1, 0, 5, 2, NULL },
	{ "01 Why I Like the Robins.flac", "Why I Like the Robins", "Hum",
	  "Why I Like the Robins", 298800, 0, 1, 0, 0, NULL },
	{ "02 Window.flac", "Window", "Hum", "Why I Like the Robins",
	  245000, 0, 1, 0, 0, NULL },
	{ "03 Last Call.flac", "Last Call", "Hum", "Why I Like the Robins",
	  178000, 0, 1, 0, 0, NULL },
	{ "01 Platform.flac", "Platform", "Demo Artist", "South Room",
	  192000, 0, 2, 0, 0, NULL },
	{ "02 Tunnel.wav", "Tunnel", "Demo Artist", "South Room",
	  301000, 0, 2, 0, 0, NULL },
};

#define LIST_ROWS 10
#define SEARCH_MAX 20
#define MUSIC_ROOT "/media/music"

/* Fixed query over the demo library. */
static const char search_q[] = "robins";
#define MUSIC_MAX 160
#define MUSIC_PER_DIR 48
#define MUSIC_DEPTH 6
#define NAME_CAP 55

static const struct node *nodes = demo_nodes;
static const int *child_ix = demo_kids;

static char card_list[MUSIC_MAX][NAME_CAP + 1];
static char card_title[MUSIC_MAX][NAME_CAP + 1];
static char card_artist[MUSIC_MAX][NAME_CAP + 1];
static char card_album[MUSIC_MAX][NAME_CAP + 1];
static char card_path[MUSIC_MAX][320];
static struct node card_nodes[MUSIC_MAX];
static int card_kids[MUSIC_MAX];
static int card_n;
static int card_on;
static dev_t card_dev;
static unsigned char meta_tried[MUSIC_MAX];
static pid_t play_pid = -1;

struct dirent_item {
	char name[256];
	int is_dir;
};

static int is_audio(const char *name)
{
	static const char *exts[] = {
		"flac", "mp3", "wav", "ogg", "aac", "m4a", NULL
	};
	const char *dot = strrchr(name, '.');
	int i;

	if (!dot || dot == name || !dot[1])
		return 0;
	dot++;
	for (i = 0; exts[i]; i++) {
		const char *a = dot;
		const char *b = exts[i];

		while (*a && *b &&
		       tolower((unsigned char)*a) == (unsigned char)*b) {
			a++;
			b++;
		}
		if (*a == '\0' && *b == '\0')
			return 1;
	}
	return 0;
}

static int item_cmp(const void *a, const void *b)
{
	const struct dirent_item *ea = a;
	const struct dirent_item *eb = b;

	if (ea->is_dir != eb->is_dir)
		return eb->is_dir - ea->is_dir;
	return strcmp(ea->name, eb->name);
}

static int add_card(const char *list, const char *title, const char *path,
		    int is_dir, int parent)
{
	struct node *n;

	if (card_n >= MUSIC_MAX)
		return -1;
	snprintf(card_list[card_n], sizeof card_list[card_n], "%s", list);
	n = &card_nodes[card_n];
	memset(n, 0, sizeof *n);
	n->list_name = card_list[card_n];
	if (title) {
		snprintf(card_title[card_n], sizeof card_title[card_n], "%s", title);
		n->title = card_title[card_n];
	}
	if (path) {
		snprintf(card_path[card_n], sizeof card_path[card_n], "%s", path);
		n->path = card_path[card_n];
	}
	n->is_dir = is_dir;
	n->parent = parent;
	return card_n++;
}

static void link_card(void)
{
	int counts[MUSIC_MAX];
	int fill[MUSIC_MAX];
	int i;
	int cursor = 0;

	memset(counts, 0, sizeof counts);
	for (i = 0; i < card_n; i++) {
		int p = card_nodes[i].parent;

		if (p >= 0 && p < card_n)
			counts[p]++;
	}
	for (i = 0; i < card_n; i++) {
		card_nodes[i].child0 = cursor;
		cursor += counts[i];
		fill[i] = 0;
	}
	for (i = 0; i < card_n; i++) {
		int p = card_nodes[i].parent;
		int slot;

		if (p < 0)
			continue;
		slot = card_nodes[p].child0 + fill[p]++;
		if (slot >= 0 && slot < MUSIC_MAX)
			card_kids[slot] = i;
	}
	for (i = 0; i < card_n; i++)
		card_nodes[i].nchild = counts[i];
}

static void title_from(const char *name, char *dst, int n)
{
	const char *dot = strrchr(name, '.');
	int len;

	if (!dot || dot == name)
		dot = name + strlen(name);
	len = (int)(dot - name);
	if (len >= n)
		len = n - 1;
	memcpy(dst, name, (size_t)len);
	dst[len] = '\0';
}

static void walk_music(const char *path, int parent, int depth)
{
	DIR *d;
	struct dirent *de;
	struct dirent_item items[MUSIC_PER_DIR];
	int n = 0;
	int i;

	if (depth >= MUSIC_DEPTH)
		return;
	d = opendir(path);
	if (!d)
		return;
	while ((de = readdir(d)) != NULL) {
		char full[320];
		struct stat st;
		int dir;

		if (de->d_name[0] == '.')
			continue;
		if (strlen(path) + 1 + strlen(de->d_name) >= sizeof full)
			continue;
		snprintf(full, sizeof full, "%s/%s", path, de->d_name);
		if (lstat(full, &st) != 0)
			continue;
		if (S_ISLNK(st.st_mode))
			continue;
		dir = S_ISDIR(st.st_mode);
		if (!dir && !is_audio(de->d_name))
			continue;
		if (n >= MUSIC_PER_DIR)
			continue;
		snprintf(items[n].name, sizeof items[n].name, "%s", de->d_name);
		items[n].is_dir = dir;
		n++;
	}
	closedir(d);
	qsort(items, (size_t)n, sizeof items[0], item_cmp);
	for (i = 0; i < n; i++) {
		char full[320];
		char title[NAME_CAP + 1];
		int id;

		snprintf(full, sizeof full, "%s/%s", path, items[i].name);
		if (items[i].is_dir) {
			id = add_card(items[i].name, NULL, NULL, 1, parent);
			if (id < 0)
				return;
			walk_music(full, id, depth + 1);
		} else {
			title_from(items[i].name, title, (int)sizeof title);
			if (add_card(items[i].name, title, full, 0, parent) < 0)
				return;
		}
	}
}

static int music_mounted(dev_t *dev)
{
	struct stat here, parent;

	if (stat(MUSIC_ROOT, &here) != 0 || !S_ISDIR(here.st_mode))
		return 0;
	if (stat("/media", &parent) != 0)
		return 0;
	if (here.st_dev == parent.st_dev)
		return 0;
	*dev = here.st_dev;
	return 1;
}

static void fill_meta(int track)
{
	struct dap_tags tags;
	struct node *n;

	if (!card_on || track < 0 || track >= card_n)
		return;
	if (meta_tried[track] || card_nodes[track].is_dir)
		return;
	meta_tried[track] = 1;
	if (!card_nodes[track].path)
		return;
	if (dap_probe_tags(card_nodes[track].path, &tags) != 0)
		return;
	n = &card_nodes[track];
	if (tags.title[0]) {
		snprintf(card_title[track], sizeof card_title[track], "%s",
			 tags.title);
		n->title = card_title[track];
	}
	if (tags.artist[0]) {
		snprintf(card_artist[track], sizeof card_artist[track], "%s",
			 tags.artist);
		n->artist = card_artist[track];
	}
	if (tags.album[0]) {
		snprintf(card_album[track], sizeof card_album[track], "%s",
			 tags.album);
		n->album = card_album[track];
	}
	if (tags.duration_ms > 0)
		n->duration_ms = tags.duration_ms;
}

/* dap-play execs ffmpeg and stays that pid. Pause is SIGSTOP on the
 * group. Next kills it and starts the new file.
 */
static void signal_play(int sig)
{
	if (play_pid <= 0)
		return;
	if (kill(-play_pid, sig) != 0)
		kill(play_pid, sig);
}

static void reap_play(void)
{
	int st;

	if (play_pid <= 0)
		return;
	if (waitpid(play_pid, &st, WNOHANG) == play_pid)
		play_pid = -1;
}

static void stop_play(void)
{
	int st, i;

	if (play_pid <= 0)
		return;
	signal_play(SIGCONT);
	signal_play(SIGTERM);
	for (i = 0; i < 50; i++) {
		if (waitpid(play_pid, &st, WNOHANG) == play_pid) {
			play_pid = -1;
			return;
		}
		poll(NULL, 0, 10);
	}
	signal_play(SIGKILL);
	waitpid(play_pid, &st, 0);
	play_pid = -1;
}

static void start_play(const char *path)
{
	pid_t pid;

	stop_play();
	if (!path || !path[0])
		return;
	pid = fork();
	if (pid < 0)
		return;
	if (pid == 0) {
		int devnull, fd, max;

		setpgid(0, 0);
		devnull = open("/dev/null", O_RDWR);
		if (devnull >= 0) {
			dup2(devnull, 0);
			if (devnull > 2)
				close(devnull);
		}
		/* Parent holds the DRM fd. The player must not. */
		max = (int)sysconf(_SC_OPEN_MAX);
		if (max < 0 || max > 1024)
			max = 1024;
		for (fd = 3; fd < max; fd++)
			close(fd);
		execlp("dap-play", "dap-play", path, (char *)NULL);
		_exit(127);
	}
	setpgid(pid, pid);
	play_pid = pid;
}

static void pause_play(int paused)
{
	reap_play();
	if (play_pid <= 0)
		return;
	signal_play(paused ? SIGSTOP : SIGCONT);
}

static void play_node(int node)
{
	fill_meta(node);
	if (node >= 0 && nodes[node].path)
		start_play(nodes[node].path);
	else
		stop_play();
}

static int scan_card(void)
{
	card_n = 0;
	memset(meta_tried, 0, sizeof meta_tried);
	if (add_card("music", NULL, NULL, 1, -1) < 0)
		return -1;
	walk_music(MUSIC_ROOT, 0, 0);
	link_card();
	return 0;
}

static void use_demo(void)
{
	nodes = demo_nodes;
	child_ix = demo_kids;
	card_on = 0;
}

struct ui {
	int folder;
	int cursor;
	int window;
	int screen_wps;
	int screen_search;
	int track;
	int paused;
	int elapsed_ms;
	int volume;
	int volume_left;
	int vol_hw; /* last step the card took, -1 until then */
	int vol_try_ms;
	int peak_l;
	int peak_r;
	int batt; /* 0 .. 100, or -1 */
	char path[128];
	char rows[LIST_ROWS][64];
	const char *row_ptr[LIST_ROWS];
	uint32_t *art_px;
	int art_w;
	int art_h;
	int art_track;
	int art_checked;
	const char *demo_cover;
	int search_hit[SEARCH_MAX];
	int search_n;
	int search_cursor;
	int search_window;
#ifdef DAP_UI_PNG
	int host_i;
#endif
};

/* /run/dap-peak is "L R", 0-100. No file is silence.
 * Host dump has no PCM, so the four WPS frames step.
 */
static int clamp_peak(int v)
{
	if (v < 0)
		return 0;
	if (v > 100)
		return 100;
	return v;
}

static int read_peak_file(int *l, int *r)
{
	FILE *f;
	int n;

	f = fopen("/run/dap-peak", "r");
	if (!f)
		return -1;
	n = fscanf(f, "%d %d", l, r);
	fclose(f);
	return n == 2 ? 1 : 0;
}

#ifdef DAP_UI_PNG
static void host_step(struct ui *ui)
{
	static const int lseq[] = { 78, 36, 91, 22 };
	static const int rseq[] = { 44, 70, 28, 63 };
	int n = ui->host_i;

	if (n > 3)
		n = 3;
	ui->peak_l = lseq[n];
	ui->peak_r = rseq[n];
	if (ui->host_i < 3)
		ui->host_i++;
}
#endif

/* 1 if the pair changed. step is the host stand-in. */
static int refresh_peaks(struct ui *ui, int step)
{
	int l = 0, r = 0, rc;

#ifndef DAP_UI_PNG
	(void)step;
#endif
	rc = read_peak_file(&l, &r);
	if (rc < 0) {
#ifdef DAP_UI_PNG
		if (!step)
			return 0;
		host_step(ui);
		return 1;
#else
		l = 0;
		r = 0;
#endif
	} else if (rc == 0) {
		return 0;
	}
	l = clamp_peak(l);
	r = clamp_peak(r);
	if (l == ui->peak_l && r == ui->peak_r)
		return 0;
	ui->peak_l = l;
	ui->peak_r = r;
	return 1;
}

static void art_drop(struct ui *ui)
{
	free(ui->art_px);
	ui->art_px = NULL;
	ui->art_w = 0;
	ui->art_h = 0;
	ui->art_track = -1;
	ui->art_checked = 0;
}

static int node_count(void)
{
	if (card_on)
		return card_n;
	return (int)(sizeof demo_nodes / sizeof demo_nodes[0]);
}

static int has_q(const char *s, const char *q)
{
	size_t nq, i;

	if (!s || !q || !q[0])
		return 0;
	nq = strlen(q);
	for (; *s; s++) {
		for (i = 0; i < nq; i++) {
			unsigned char a = (unsigned char)s[i];
			unsigned char b = (unsigned char)q[i];

			if (!a)
				return 0;
			if (tolower(a) != tolower(b))
				break;
		}
		if (i == nq)
			return 1;
	}
	return 0;
}

static void search_fill(struct ui *ui)
{
	int i, n = node_count();

	ui->search_n = 0;
	for (i = 0; i < n; i++) {
		if (!nodes[i].is_dir || nodes[i].parent < 0)
			continue;
		if (!has_q(nodes[i].list_name, search_q))
			continue;
		if (ui->search_n < SEARCH_MAX)
			ui->search_hit[ui->search_n++] = i;
	}
	for (i = 0; i < n; i++) {
		if (nodes[i].is_dir)
			continue;
		if (!has_q(nodes[i].list_name, search_q) &&
		    !has_q(nodes[i].title, search_q))
			continue;
		if (ui->search_n < SEARCH_MAX)
			ui->search_hit[ui->search_n++] = i;
	}
}

static void bind_demo_cover(struct ui *ui)
{
	static const char *cands[] = {
		"demo-cover.jpg",
		"/usr/share/dap-ui/demo-cover.jpg",
		NULL
	};
	int i;

	ui->demo_cover = NULL;
	for (i = 0; cands[i]; i++) {
		if (access(cands[i], R_OK) == 0) {
			ui->demo_cover = cands[i];
			return;
		}
	}
}

static void reset_nav(struct ui *ui)
{
	ui->folder = 0;
	ui->cursor = 0;
	ui->window = 0;
	ui->screen_wps = 0;
	ui->screen_search = 0;
	ui->search_n = 0;
	ui->track = -1;
	ui->elapsed_ms = 0;
	ui->paused = 0;
	ui->volume_left = 0;
	art_drop(ui);
	stop_play();
}

/* 1 if the list source changed. No card keeps the demo. */
static int library_sync(struct ui *ui)
{
	dev_t dev;

	if (!music_mounted(&dev)) {
		if (!card_on)
			return 0;
		use_demo();
		reset_nav(ui);
		return 1;
	}
	if (card_on && dev == card_dev)
		return 0;
	if (scan_card() != 0) {
		use_demo();
		reset_nav(ui);
		return 1;
	}
	card_dev = dev;
	nodes = card_nodes;
	child_ix = card_kids;
	card_on = 1;
	reset_nav(ui);
	return 1;
}

/* Registers 15 and 16 via the card Volume control.
 * dap_vol_code() is the 0-100 line. Misses until the
 * module is bound; ui_tick tries once a second.
 * The host PNG build does not open a sound card.
 */
static void write_dac_volume(struct ui *ui)
{
#ifdef DAP_UI_PNG
	ui->vol_try_ms = 1000;
	ui->vol_hw = ui->volume;
#else
	char num[8];
	pid_t pid;
	int st;

	ui->vol_try_ms = 1000;
	snprintf(num, sizeof num, "%d", dap_vol_code(ui->volume));
	pid = fork();
	if (pid < 0)
		return;
	if (pid == 0) {
		int fd = open("/dev/null", O_WRONLY);

		if (fd >= 0) {
			dup2(fd, 1);
			dup2(fd, 2);
			if (fd > 2)
				close(fd);
		}
		execlp("amixer", "amixer", "-c", "dap-es9038q2m",
		       "sset", "Volume", num, (char *)NULL);
		_exit(127);
	}
	while (waitpid(pid, &st, 0) < 0) {
		if (errno != EINTR)
			return;
	}
	if (WIFEXITED(st) && WEXITSTATUS(st) == 0)
		ui->vol_hw = ui->volume;
#endif
}

struct ui *ui_create(void)
{
	struct ui *ui = calloc(1, sizeof *ui);

	if (!ui)
		return NULL;
	ui->folder = 0;
	ui->volume = 12;
	ui->vol_hw = -1;
	ui->track = -1;
	ui->art_track = -1;
	ui->batt = -1;
	use_demo();
	bind_demo_cover(ui);
	library_sync(ui);
	write_dac_volume(ui);
	return ui;
}

void ui_free(struct ui *ui)
{
	if (!ui)
		return;
	stop_play();
	free(ui->art_px);
	free(ui);
}

static int highlighted(const struct ui *ui)
{
	const struct node *dir = &nodes[ui->folder];

	if (ui->cursor < 0 || ui->cursor >= dir->nchild)
		return -1;
	return child_ix[dir->child0 + ui->cursor];
}

static void clamp_window(struct ui *ui)
{
	const struct node *dir = &nodes[ui->folder];

	if (dir->nchild <= 0) {
		ui->cursor = 0;
		ui->window = 0;
		return;
	}
	if (ui->cursor < 0)
		ui->cursor = 0;
	if (ui->cursor >= dir->nchild)
		ui->cursor = dir->nchild - 1;
	if (ui->cursor < ui->window)
		ui->window = ui->cursor;
	if (ui->cursor >= ui->window + LIST_ROWS)
		ui->window = ui->cursor - LIST_ROWS + 1;
}

static void move_cursor(struct ui *ui, int delta)
{
	ui->cursor += delta;
	clamp_window(ui);
}

static void enter_dir(struct ui *ui, int node)
{
	ui->folder = node;
	ui->cursor = 0;
	ui->window = 0;
	ui->screen_wps = 0;
	ui->screen_search = 0;
	ui->volume_left = 0;
}

static void start_track(struct ui *ui, int node)
{
	ui->track = node;
	ui->paused = 0;
	ui->elapsed_ms = 0;
	ui->screen_wps = 1;
	ui->screen_search = 0;
	ui->volume_left = 0;
	ui->folder = nodes[node].parent;
	play_node(node);
}

static void step_track(struct ui *ui, int delta)
{
	int parent, pos, i, np, n;
	const struct node *dir;

	if (ui->track < 0) {
		if (ui->screen_search)
			return;
		if (!ui->screen_wps)
			move_cursor(ui, delta > 0 ? LIST_ROWS : -LIST_ROWS);
		return;
	}
	parent = nodes[ui->track].parent;
	dir = &nodes[parent];
	pos = -1;
	for (i = 0; i < dir->nchild; i++) {
		if (child_ix[dir->child0 + i] == ui->track)
			pos = i;
	}
	if (pos < 0)
		return;
	np = pos + delta;
	if (np < 0)
		np = 0;
	if (np >= dir->nchild)
		np = dir->nchild - 1;
	n = child_ix[dir->child0 + np];
	if (nodes[n].is_dir)
		return;
	ui->track = n;
	ui->elapsed_ms = 0;
	ui->paused = 0;
	ui->screen_wps = 1;
	ui->volume_left = 0;
	ui->folder = parent;
	play_node(n);
}

static void clamp_search(struct ui *ui)
{
	if (ui->search_n <= 0) {
		ui->search_cursor = 0;
		ui->search_window = 0;
		return;
	}
	if (ui->search_cursor < 0)
		ui->search_cursor = 0;
	if (ui->search_cursor >= ui->search_n)
		ui->search_cursor = ui->search_n - 1;
	if (ui->search_cursor < ui->search_window)
		ui->search_window = ui->search_cursor;
	if (ui->search_cursor >= ui->search_window + LIST_ROWS)
		ui->search_window = ui->search_cursor - LIST_ROWS + 1;
}

static void open_search(struct ui *ui)
{
	ui->screen_wps = 0;
	ui->screen_search = 1;
	ui->volume_left = 0;
	search_fill(ui);
	ui->search_cursor = 0;
	ui->search_window = 0;
}

static int search_pick(struct ui *ui)
{
	int n;

	if (ui->search_cursor < 0 || ui->search_cursor >= ui->search_n)
		return 0;
	n = ui->search_hit[ui->search_cursor];
	ui->screen_search = 0;
	if (nodes[n].is_dir)
		enter_dir(ui, n);
	else
		start_track(ui, n);
	return 1;
}

static void go_parent(struct ui *ui)
{
	int parent, i;
	const struct node *dir;

	if (ui->screen_search) {
		ui->screen_search = 0;
		ui->volume_left = 0;
		return;
	}
	if (ui->screen_wps) {
		ui->screen_wps = 0;
		ui->volume_left = 0;
		if (ui->track >= 0)
			ui->folder = nodes[ui->track].parent;
		return;
	}
	parent = nodes[ui->folder].parent;
	if (parent < 0) {
		open_search(ui);
		return;
	}
	dir = &nodes[parent];
	ui->cursor = 0;
	for (i = 0; i < dir->nchild; i++) {
		if (child_ix[dir->child0 + i] == ui->folder)
			ui->cursor = i;
	}
	ui->folder = parent;
	ui->window = 0;
	clamp_window(ui);
}

static void on_select(struct ui *ui)
{
	int n;

	if (ui->screen_search) {
		search_pick(ui);
		return;
	}
	if (ui->screen_wps) {
		ui->screen_wps = 0;
		ui->volume_left = 0;
		return;
	}
	n = highlighted(ui);
	if (n < 0)
		return;
	if (nodes[n].is_dir)
		enter_dir(ui, n);
	else
		start_track(ui, n);
}

static void on_play(struct ui *ui)
{
	int n;

	ui->volume_left = 0;
	if (ui->screen_search) {
		search_pick(ui);
		return;
	}
	if (ui->screen_wps && ui->track >= 0) {
		ui->paused = !ui->paused;
		pause_play(ui->paused);
		return;
	}
	n = highlighted(ui);
	if (n >= 0 && !nodes[n].is_dir)
		start_track(ui, n);
	else if (ui->track >= 0) {
		ui->screen_wps = 1;
		ui->paused = !ui->paused;
		pause_play(ui->paused);
	}
}

static void on_scroll(struct ui *ui, int dir)
{
	if (ui->screen_search) {
		ui->search_cursor -= dir;
		clamp_search(ui);
		return;
	}
	if (ui->screen_wps) {
		int v = ui->volume + dir;

		if (v < 0)
			v = 0;
		if (v > DAP_VOL_MAX)
			v = DAP_VOL_MAX;
		ui->volume_left = 2000;
		if (v != ui->volume) {
			ui->volume = v;
			write_dac_volume(ui);
		}
		return;
	}
	move_cursor(ui, -dir);
}

int ui_handle_line(struct ui *ui, const char *line)
{
	char buf[64];
	size_t n;

	if (!line)
		return 0;
	n = strlen(line);
	while (n && (line[n - 1] == '\n' || line[n - 1] == '\r' ||
		     line[n - 1] == ' '))
		n--;
	if (n >= sizeof buf)
		n = sizeof buf - 1;
	memcpy(buf, line, n);
	buf[n] = '\0';

	if (!strcmp(buf, "scroll +1"))
		on_scroll(ui, +1);
	else if (!strcmp(buf, "scroll -1"))
		on_scroll(ui, -1);
	else if (!strcmp(buf, "select"))
		on_select(ui);
	else if (!strcmp(buf, "menu"))
		go_parent(ui);
	else if (!strcmp(buf, "play"))
		on_play(ui);
	else if (!strcmp(buf, "prev"))
		step_track(ui, -1);
	else if (!strcmp(buf, "next"))
		step_track(ui, +1);
	else
		return 0;
	return 1;
}

/* MAX17055 RepSOC. -1 when the file is missing or not a percent. */
static int read_batt(void)
{
	FILE *f;
	int v;

	f = fopen("/sys/class/power_supply/max170xx_battery/capacity", "r");
	if (!f)
		return -1;
	if (fscanf(f, "%d", &v) != 1) {
		fclose(f);
		return -1;
	}
	fclose(f);
	if (v < 0 || v > 100)
		return -1;
	return v;
}

static int refresh_batt(struct ui *ui)
{
	int v = read_batt();

	if (v == ui->batt)
		return 0;
	ui->batt = v;
	return 1;
}

int ui_tick(struct ui *ui, int ms)
{
	int changed = 0;
	int sec_before;

	if (ms < 0)
		ms = 0;
	if (library_sync(ui))
		changed = 1;
	reap_play();
	if (refresh_peaks(ui, 0))
		changed = 1;
	if (refresh_batt(ui))
		changed = 1;
	if (ui->vol_hw != ui->volume) {
		ui->vol_try_ms -= ms;
		if (ui->vol_try_ms <= 0)
			write_dac_volume(ui);
	}
	if (ui->volume_left > 0) {
		ui->volume_left -= ms;
		if (ui->volume_left <= 0) {
			ui->volume_left = 0;
			changed = 1;
		}
	}
	if (ui->screen_wps && ui->track >= 0 && !ui->paused) {
		sec_before = ui->elapsed_ms / 1000;
		ui->elapsed_ms += ms;
		if (ui->elapsed_ms > nodes[ui->track].duration_ms)
			ui->elapsed_ms = nodes[ui->track].duration_ms;
		if (ui->elapsed_ms / 1000 != sec_before)
			changed = 1;
	}
	return changed;
}

static void build_path(struct ui *ui)
{
	int chain[8];
	int n = 0;
	int folder = ui->folder;
	int i;
	size_t used = 0;

	while (folder >= 0 && n < 8) {
		chain[n++] = folder;
		folder = nodes[folder].parent;
	}
	ui->path[0] = '\0';
	for (i = n - 1; i >= 0; i--) {
		const char *name = nodes[chain[i]].list_name;
		size_t len = strlen(name);

		if (used && used + 3 < sizeof ui->path) {
			memcpy(ui->path + used, " / ", 3);
			used += 3;
		}
		if (used + len >= sizeof ui->path)
			break;
		memcpy(ui->path + used, name, len);
		used += len;
		ui->path[used] = '\0';
	}
}

static void sync_art(struct ui *ui)
{
	const char *path = NULL;
	int track;

	if (!ui->screen_wps || ui->track < 0)
		return;
	track = ui->track;
	if (ui->art_checked && ui->art_track == track)
		return;
	free(ui->art_px);
	ui->art_px = NULL;
	ui->art_w = 0;
	ui->art_h = 0;
	ui->art_track = track;
	ui->art_checked = 1;
	if (nodes[track].path)
		path = nodes[track].path;
	else if (ui->demo_cover && nodes[track].album &&
		 !strcmp(nodes[track].album, "Why I Like the Robins"))
		path = ui->demo_cover;
	if (!path)
		return;
	if (dap_art_load(path, &ui->art_px, &ui->art_w, &ui->art_h) != 0) {
		ui->art_px = NULL;
		ui->art_w = 0;
		ui->art_h = 0;
	}
}

void ui_draw(struct ui *ui, uint32_t *fb)
{
	refresh_batt(ui);
	if (ui->screen_wps && ui->track >= 0) {
		struct dap_wps_view wps;
		const struct node *t = &nodes[ui->track];
		const struct node *dir = &nodes[t->parent];
		int i, index = 1;

		for (i = 0; i < dir->nchild; i++) {
			if (child_ix[dir->child0 + i] == ui->track)
				index = i + 1;
		}
		sync_art(ui);
		refresh_peaks(ui, 1);
		memset(&wps, 0, sizeof wps);
		wps.title = t->title;
		wps.artist = t->artist;
		wps.album = t->album;
		wps.transport = ui->paused ? "pause" : "play";
		wps.elapsed_ms = ui->elapsed_ms;
		wps.duration_ms = t->duration_ms;
		wps.index = index;
		wps.count = dir->nchild;
		wps.show_volume = ui->volume_left > 0;
		wps.volume = ui->volume;
		wps.peak_l = ui->peak_l;
		wps.peak_r = ui->peak_r;
		wps.art = ui->art_px;
		wps.art_w = ui->art_w;
		wps.art_h = ui->art_h;
		wps.batt = ui->batt;
		dap_draw_wps(fb, &wps);
		return;
	}

	if (ui->screen_search) {
		struct dap_list_view list;
		int i, n = 0;

		for (i = ui->search_window; i < ui->search_n && n < LIST_ROWS; i++) {
			const struct node *c = &nodes[ui->search_hit[i]];

			snprintf(ui->rows[n], sizeof ui->rows[n], "%s%s",
				 c->list_name, c->is_dir ? "/" : "");
			ui->row_ptr[n] = ui->rows[n];
			n++;
		}
		memset(&list, 0, sizeof list);
		list.path = search_q;
		list.rows = ui->row_ptr;
		list.nrows = n;
		list.selected = ui->search_cursor - ui->search_window;
		list.tab = 1;
		list.batt = ui->batt;
		dap_draw_list(fb, &list);
		return;
	}

	{
		struct dap_list_view list;
		const struct node *dir = &nodes[ui->folder];
		int i, n = 0;

		build_path(ui);
		for (i = ui->window; i < dir->nchild && n < LIST_ROWS; i++) {
			int child = child_ix[dir->child0 + i];
			const struct node *c = &nodes[child];

			snprintf(ui->rows[n], sizeof ui->rows[n], "%s%s",
				 c->list_name, c->is_dir ? "/" : "");
			ui->row_ptr[n] = ui->rows[n];
			n++;
		}
		memset(&list, 0, sizeof list);
		list.path = ui->path;
		list.rows = ui->row_ptr;
		list.nrows = n;
		list.selected = ui->cursor - ui->window;
		list.batt = ui->batt;
		dap_draw_list(fb, &list);
	}
}

void ui_status(const struct ui *ui, char *buf, int n)
{
	const char *row = "";
	const char *screen;
	const char *path;
	int h;

	if (ui->screen_wps)
		screen = "wps";
	else if (ui->screen_search)
		screen = "search";
	else
		screen = "files";
	if (ui->screen_search) {
		path = search_q;
		if (ui->search_cursor >= 0 && ui->search_cursor < ui->search_n)
			row = nodes[ui->search_hit[ui->search_cursor]].list_name;
	} else {
		path = nodes[ui->folder].list_name;
		h = highlighted(ui);
		if (!ui->screen_wps && h >= 0)
			row = nodes[h].list_name;
	}
	snprintf(buf, n,
		 "screen=%s path=%s row=%s track=%s paused=%d vol=%d showvol=%d elapsed=%d art=%d peak=%d,%d artist=%s album=%s dur=%d batt=%d",
		 screen, path, row,
		 ui->track >= 0 ? nodes[ui->track].title : "-",
		 ui->paused, ui->volume, ui->volume_left > 0, ui->elapsed_ms,
		 (ui->screen_wps && ui->art_px) ? 1 : 0,
		 ui->peak_l, ui->peak_r,
		 ui->track >= 0 && nodes[ui->track].artist ? nodes[ui->track].artist : "",
		 ui->track >= 0 && nodes[ui->track].album ? nodes[ui->track].album : "",
		 ui->track >= 0 ? nodes[ui->track].duration_ms : 0,
		 ui->batt);
}
