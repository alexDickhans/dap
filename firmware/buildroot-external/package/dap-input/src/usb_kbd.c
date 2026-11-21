#include "events.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

static int bit_set(const unsigned char *bits, unsigned int n)
{
	return (bits[n / 8] >> (n % 8)) & 1;
}

static int looks_like_keyboard(int fd)
{
	unsigned char evbits[(EV_MAX + 7) / 8];
	unsigned char keybits[(KEY_MAX + 7) / 8];

	memset(evbits, 0, sizeof evbits);
	memset(keybits, 0, sizeof keybits);
	if (ioctl(fd, EVIOCGBIT(0, sizeof evbits), evbits) < 0)
		return 0;
	if (!bit_set(evbits, EV_KEY))
		return 0;
	if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keybits), keybits) < 0)
		return 0;
	return bit_set(keybits, KEY_ENTER) && bit_set(keybits, KEY_SPACE);
}

int dap_open_usb_kbd(const char *path)
{
	char node[64];
	int i;

	if (path && path[0]) {
		int fd = open(path, O_RDONLY | O_CLOEXEC);

		if (fd < 0) {
			fprintf(stderr, "dap-input: open %s: %s\n",
				path, strerror(errno));
			return -1;
		}
		return fd;
	}

	for (i = 0; i < 32; i++) {
		int fd;

		snprintf(node, sizeof node, "/dev/input/event%d", i);
		fd = open(node, O_RDONLY | O_CLOEXEC);
		if (fd < 0)
			continue;
		if (looks_like_keyboard(fd)) {
			fprintf(stderr, "dap-input: keyboard %s\n", node);
			return fd;
		}
		close(fd);
	}
	return -1;
}

int dap_read_usb_key(int fd, enum dap_ui_event *out)
{
	struct input_event ev;
	ssize_t n;

	n = read(fd, &ev, sizeof ev);
	if (n == 0)
		return 0;
	if (n < 0) {
		if (errno == EINTR)
			return 0;
		return -1;
	}
	if (n != (ssize_t)sizeof ev)
		return 0;
	if (ev.type != EV_KEY) {
		*out = DAP_UI_NONE;
		return 1;
	}
	*out = dap_map_key(ev.code, ev.value);
	return 1;
}
