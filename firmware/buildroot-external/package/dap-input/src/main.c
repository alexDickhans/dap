#include "events.h"

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

int dap_open_usb_kbd(const char *path);
int dap_read_usb_key(int fd, enum dap_ui_event *out);
int dap_input_board_open(void);

static volatile sig_atomic_t stop;

static void on_signal(int sig)
{
	(void)sig;
	stop = 1;
}

static int write_all(int fd, const char *buf)
{
	size_t len = strlen(buf);
	size_t off = 0;

	while (off < len) {
		ssize_t n = write(fd, buf + off, len - off);

		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		off += (size_t)n;
	}
	return 0;
}

static int listen_socket(const char *path)
{
	struct sockaddr_un addr;
	int fd;

	fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (fd < 0)
		return -1;
	memset(&addr, 0, sizeof addr);
	addr.sun_family = AF_UNIX;
	if (strlen(path) >= sizeof addr.sun_path) {
		close(fd);
		return -1;
	}
	memcpy(addr.sun_path, path, strlen(path) + 1);
	unlink(path);
	if (bind(fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
		close(fd);
		return -1;
	}
	if (listen(fd, 1) < 0) {
		close(fd);
		return -1;
	}
	return fd;
}

static int run_usb(const char *dev, int out_fd, int listen_fd)
{
	int kbd = -1;
	int client = out_fd;

	while (!stop) {
		struct pollfd pfds[2];
		int nfds = 0;
		enum dap_ui_event ev = DAP_UI_NONE;
		const char *line;
		int rc;

		if (kbd < 0) {
			kbd = dap_open_usb_kbd(dev);
			if (kbd < 0) {
				if (dev && dev[0])
					return 1;
				sleep(1);
				continue;
			}
		}

		pfds[nfds].fd = kbd;
		pfds[nfds].events = POLLIN;
		nfds++;
		if (listen_fd >= 0 && client < 0) {
			pfds[nfds].fd = listen_fd;
			pfds[nfds].events = POLLIN;
			nfds++;
		}

		rc = poll(pfds, (nfds_t)nfds, 1000);
		if (rc < 0) {
			if (errno == EINTR)
				continue;
			return 1;
		}
		if (rc == 0)
			continue;

		if (listen_fd >= 0 && client < 0 &&
		    (pfds[nfds - 1].revents & POLLIN)) {
			client = accept(listen_fd, NULL, NULL);
			if (client >= 0)
				fprintf(stderr, "dap-input: client connected\n");
		}

		if (!(pfds[0].revents & POLLIN))
			continue;

		rc = dap_read_usb_key(kbd, &ev);
		if (rc < 0) {
			close(kbd);
			kbd = -1;
			continue;
		}
		if (rc == 0 || ev == DAP_UI_NONE)
			continue;
		line = dap_ui_event_line(ev);
		if (!line || client < 0)
			continue;
		if (write_all(client, line) < 0) {
			if (client != out_fd)
				close(client);
			client = (out_fd >= 0) ? out_fd : -1;
		}
	}
	if (kbd >= 0)
		close(kbd);
	return 0;
}

static void usage(void)
{
	fprintf(stderr,
		"usage: dap-input [-b usb-kbd|input-board] [-d /dev/input/eventN]\n"
		"                 [--stdout | --socket PATH]\n"
		"default backend is usb-kbd, socket /run/dap-input.sock\n"
		"keys: up/down scroll, enter select, esc menu, space play,\n"
		"      left prev, right next\n");
}

int main(int argc, char **argv)
{
	const char *backend = "usb-kbd";
	const char *dev = NULL;
	const char *sock_path = "/run/dap-input.sock";
	int use_stdout = 0;
	int i;
	int listen_fd = -1;
	int rc;

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-b") && i + 1 < argc) {
			backend = argv[++i];
		} else if (!strcmp(argv[i], "-d") && i + 1 < argc) {
			dev = argv[++i];
		} else if (!strcmp(argv[i], "--stdout")) {
			use_stdout = 1;
		} else if (!strcmp(argv[i], "--socket") && i + 1 < argc) {
			sock_path = argv[++i];
		} else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
			usage();
			return 0;
		} else {
			usage();
			return 2;
		}
	}

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	if (!strcmp(backend, "input-board"))
		return dap_input_board_open() < 0 ? 1 : 0;

	if (strcmp(backend, "usb-kbd") != 0) {
		fprintf(stderr, "dap-input: unknown backend %s\n", backend);
		return 2;
	}

	if (use_stdout)
		return run_usb(dev, STDOUT_FILENO, -1);

	listen_fd = listen_socket(sock_path);
	if (listen_fd < 0) {
		fprintf(stderr, "dap-input: socket %s: %s\n",
			sock_path, strerror(errno));
		return 1;
	}
	fprintf(stderr, "dap-input: listening on %s\n", sock_path);
	rc = run_usb(dev, -1, listen_fd);
	close(listen_fd);
	unlink(sock_path);
	return rc;
}
