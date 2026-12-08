#include "draw.h"
#include "ui.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#ifdef DAP_UI_PNG
int dap_write_png(const char *path, const uint32_t *px, int w, int h);
#endif

#ifdef DAP_UI_DRM
struct dap_drm *dap_drm_open(void);
void dap_drm_present(struct dap_drm *d, const uint32_t *fb, int w, int h);
void dap_drm_close(struct dap_drm *d);
#endif

static volatile sig_atomic_t stop;

static void on_signal(int sig)
{
	(void)sig;
	stop = 1;
}

static void usage(void)
{
	fprintf(stderr,
		"usage: dap-ui [--socket PATH]\n"
#ifdef DAP_UI_PNG
		"       dap-ui --dump-shots DIR\n"
#endif
		"default socket is /run/dap-input.sock\n"
		"events: scroll +1, scroll -1, select, menu, play, prev, next\n");
}

#ifdef DAP_UI_PNG
static void shot(struct ui *ui, uint32_t *fb, const char *dir, const char *name)
{
	char path[512];
	char st[256];

	snprintf(path, sizeof path, "%s/%s", dir, name);
	ui_draw(ui, fb);
	if (dap_write_png(path, fb, DAP_W, DAP_H) != 0) {
		fprintf(stderr, "dap-ui: write %s failed\n", path);
		exit(1);
	}
	ui_status(ui, st, sizeof st);
	fprintf(stderr, "%s %s\n", name, st);
}

static int dump_shots(const char *dir)
{
	struct ui *ui;
	uint32_t *fb;
	char st[256];

	if (mkdir(dir, 0755) < 0 && errno != EEXIST) {
		fprintf(stderr, "dap-ui: mkdir %s: %s\n", dir, strerror(errno));
		return 1;
	}
	ui = ui_create();
	fb = calloc((size_t)DAP_W * DAP_H, sizeof *fb);
	if (!ui || !fb)
		return 1;
	if (dap_vol_code(100) != 0 || dap_vol_code(0) != 102 ||
	    dap_vol_code(50) != 51)
		return 1;

	shot(ui, fb, dir, "dap-ui-library.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "row=Why I Like the Robins"))
		return 1;

	if (!ui_handle_line(ui, "scroll -1"))
		return 1;
	shot(ui, fb, dir, "dap-ui-library-scrolled.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "row=South Room"))
		return 1;

	if (!ui_handle_line(ui, "scroll +1") || !ui_handle_line(ui, "select"))
		return 1;
	shot(ui, fb, dir, "dap-ui-tracks.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "row=01 Why I Like the Robins.flac"))
		return 1;

	if (!ui_handle_line(ui, "select"))
		return 1;
	ui_tick(ui, 72000);
	shot(ui, fb, dir, "dap-ui-now-playing.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "track=Why I Like the Robins") || !strstr(st, "paused=0") ||
	    !strstr(st, "elapsed=72000") || !strstr(st, "art=1"))
		return 1;

	if (!ui_handle_line(ui, "scroll +1"))
		return 1;
	shot(ui, fb, dir, "dap-ui-volume.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "showvol=1") || !strstr(st, "vol=13") ||
	    !strstr(st, "art=1"))
		return 1;

	if (!ui_handle_line(ui, "play"))
		return 1;
	shot(ui, fb, dir, "dap-ui-paused.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "paused=1") || !strstr(st, "showvol=0") ||
	    !strstr(st, "art=1"))
		return 1;

	if (!ui_handle_line(ui, "next"))
		return 1;
	shot(ui, fb, dir, "dap-ui-next.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "track=Window") || !strstr(st, "paused=0") ||
	    !strstr(st, "elapsed=0") || !strstr(st, "art=1"))
		return 1;

	if (!ui_handle_line(ui, "menu"))
		return 1;
	shot(ui, fb, dir, "dap-ui-menu.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "screen=files") ||
	    !strstr(st, "path=Why I Like the Robins"))
		return 1;

	if (!ui_handle_line(ui, "menu") || !ui_handle_line(ui, "menu"))
		return 1;
	shot(ui, fb, dir, "dap-ui-search.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "screen=search") || !strstr(st, "path=robins") ||
	    !strstr(st, "row=Why I Like the Robins"))
		return 1;

	if (!ui_handle_line(ui, "menu"))
		return 1;
	shot(ui, fb, dir, "dap-ui-files.png");
	ui_status(ui, st, sizeof st);
	if (!strstr(st, "screen=files") || !strstr(st, "path=Music") ||
	    !strstr(st, "row=Why I Like the Robins"))
		return 1;

	if (ui_handle_line(ui, "not-an-event"))
		return 1;

	free(fb);
	ui_free(ui);
	return 0;
}
#endif

static int connect_sock(const char *path)
{
	struct sockaddr_un addr;
	int fd;

	fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	memset(&addr, 0, sizeof addr);
	addr.sun_family = AF_UNIX;
	if (strlen(path) >= sizeof addr.sun_path) {
		close(fd);
		return -1;
	}
	memcpy(addr.sun_path, path, strlen(path) + 1);
	if (connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
		close(fd);
		return -1;
	}
	return fd;
}

static int run_socket(const char *path)
{
	struct ui *ui = ui_create();
	uint32_t *fb = calloc((size_t)DAP_W * DAP_H, sizeof *fb);
	int sock = -1;
	char acc[256];
	size_t acc_n = 0;
#ifdef DAP_UI_DRM
	struct dap_drm *drm = dap_drm_open();
#endif

	if (!ui || !fb)
		return 1;
	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);
	ui_draw(ui, fb);
#ifdef DAP_UI_DRM
	if (drm)
		dap_drm_present(drm, fb, DAP_W, DAP_H);
#else
	fprintf(stderr, "dap-ui: built without DRM; reading events only\n");
#endif
	while (!stop) {
		struct pollfd pfd;
		int rc;
		char buf[256];
		ssize_t n;
		int dirty = 0;

		if (sock < 0) {
			sock = connect_sock(path);
			if (sock < 0) {
				poll(NULL, 0, 500);
				continue;
			}
			fprintf(stderr, "dap-ui: connected %s\n", path);
			acc_n = 0;
		}
		pfd.fd = sock;
		pfd.events = POLLIN;
		rc = poll(&pfd, 1, 200);
		if (rc < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (rc == 0) {
			if (ui_tick(ui, 200))
				dirty = 1;
		} else if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
			close(sock);
			sock = -1;
			continue;
		} else if (pfd.revents & POLLIN) {
			n = read(sock, buf, sizeof buf);
			if (n <= 0) {
				close(sock);
				sock = -1;
				continue;
			}
			for (ssize_t i = 0; i < n; i++) {
				if (buf[i] == '\n') {
					acc[acc_n] = '\0';
					if (ui_handle_line(ui, acc))
						dirty = 1;
					acc_n = 0;
				} else if (acc_n + 1 < sizeof acc) {
					acc[acc_n++] = buf[i];
				}
			}
		}
		if (dirty) {
			ui_draw(ui, fb);
#ifdef DAP_UI_DRM
			if (drm)
				dap_drm_present(drm, fb, DAP_W, DAP_H);
#endif
		}
	}
	if (sock >= 0)
		close(sock);
#ifdef DAP_UI_DRM
	dap_drm_close(drm);
#endif
	free(fb);
	ui_free(ui);
	return 0;
}

int main(int argc, char **argv)
{
	const char *sock = "/run/dap-input.sock";
	int i;

	for (i = 1; i < argc; i++) {
#ifdef DAP_UI_PNG
		if (!strcmp(argv[i], "--dump-shots") && i + 1 < argc)
			return dump_shots(argv[++i]);
#endif
		if (!strcmp(argv[i], "--socket") && i + 1 < argc) {
			sock = argv[++i];
		} else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
			usage();
			return 0;
		} else {
			usage();
			return 2;
		}
	}
	return run_socket(sock);
}
