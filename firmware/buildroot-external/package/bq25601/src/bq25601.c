/*
 * Hold U4 IINDPM at USB500 until the CM3 USB gadget is configured,
 * then write 2 A (1C of a 2 Ah cell, 5 V input). BQ25601D's own
 * D+/D- detect will otherwise program 2.4 A on a DCP before that.
 *
 * The in-tree bq256xx driver is left off. Its probe writes 2.4 A.
 */
#include "bq25601.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

static volatile sig_atomic_t stop;

static void on_signal(int sig)
{
	(void)sig;
	stop = 1;
}

static int iindpm_code(int ma)
{
	int code;

	if (ma < BQ25601_IIN_OFFSET_MA)
		return -1;
	code = (ma - BQ25601_IIN_OFFSET_MA) / BQ25601_IIN_STEP_MA;
	if (code > BQ25601_IINDPM_MASK)
		return -1;
	return code;
}

static int i2c_read_reg(int fd, uint8_t reg, uint8_t *val)
{
	struct i2c_msg msgs[2];
	struct i2c_rdwr_ioctl_data xfer;

	msgs[0].addr = BQ25601_ADDR;
	msgs[0].flags = 0;
	msgs[0].len = 1;
	msgs[0].buf = &reg;
	msgs[1].addr = BQ25601_ADDR;
	msgs[1].flags = I2C_M_RD;
	msgs[1].len = 1;
	msgs[1].buf = val;
	xfer.msgs = msgs;
	xfer.nmsgs = 2;
	if (ioctl(fd, I2C_RDWR, &xfer) < 0)
		return -1;
	return 0;
}

static int i2c_write_reg(int fd, uint8_t reg, uint8_t val)
{
	uint8_t buf[2];
	struct i2c_msg msg;
	struct i2c_rdwr_ioctl_data xfer;

	buf[0] = reg;
	buf[1] = val;
	msg.addr = BQ25601_ADDR;
	msg.flags = 0;
	msg.len = 2;
	msg.buf = buf;
	xfer.msgs = &msg;
	xfer.nmsgs = 1;
	if (ioctl(fd, I2C_RDWR, &xfer) < 0)
		return -1;
	return 0;
}

/* First UDC, same pick as dap-usb-gadget.sh. */
static int udc_configured(void)
{
	DIR *dir;
	struct dirent *de;
	char path[384];
	char buf[32];
	int fd;
	int n;
	int configured = 0;

	dir = opendir("/sys/class/udc");
	if (!dir)
		return 0;
	while ((de = readdir(dir)) != NULL) {
		if (de->d_name[0] == '.')
			continue;
		if (snprintf(path, sizeof path, "/sys/class/udc/%s/state",
			     de->d_name) >= (int)sizeof path)
			break;
		fd = open(path, O_RDONLY);
		if (fd < 0)
			break;
		n = (int)read(fd, buf, sizeof buf - 1);
		close(fd);
		if (n < 0)
			break;
		if (n > 0 && buf[n - 1] == '\n')
			n--;
		buf[n] = '\0';
		configured = strcmp(buf, "configured") == 0;
		break;
	}
	closedir(dir);
	return configured;
}

static int find_bus(void)
{
	DIR *dir;
	struct dirent *de;
	char path[320];
	char compat[64];
	int fd;
	int n;
	int bus;
	unsigned int addr;

	dir = opendir("/sys/bus/i2c/devices");
	if (!dir)
		return -1;
	while ((de = readdir(dir)) != NULL) {
		if (sscanf(de->d_name, "%d-%x", &bus, &addr) != 2)
			continue;
		if (addr != BQ25601_ADDR)
			continue;
		snprintf(path, sizeof path,
			 "/sys/bus/i2c/devices/%s/of_node/compatible",
			 de->d_name);
		fd = open(path, O_RDONLY);
		if (fd < 0)
			continue;
		n = (int)read(fd, compat, sizeof compat - 1);
		close(fd);
		if (n < 0)
			continue;
		compat[n] = '\0';
		if (!strstr(compat, "bq25601"))
			continue;
		closedir(dir);
		return bus;
	}
	closedir(dir);
	return -1;
}

static int open_bus(int bus)
{
	char path[32];
	int fd;

	snprintf(path, sizeof path, "/dev/i2c-%d", bus);
	fd = open(path, O_RDWR);
	if (fd < 0)
		return -1;
	return fd;
}

/* 0 unchanged, 1 written, -1 error. Does not write on OTG boost. */
static int hold_iindpm(int fd, int ma)
{
	uint8_t cur;
	uint8_t next;
	int code;
	int now;

	if (i2c_read_reg(fd, BQ25601_REG_STAT, &cur) < 0)
		return -1;
	if ((cur & BQ25601_VBUS_STAT_MASK) == BQ25601_VBUS_OTG)
		return 0;

	code = iindpm_code(ma);
	if (code < 0)
		return 0;
	if (i2c_read_reg(fd, BQ25601_REG_IINDPM, &cur) < 0)
		return -1;
	if ((cur & BQ25601_IINDPM_MASK) == code)
		return 0;
	next = (cur & (uint8_t)~BQ25601_IINDPM_MASK) | (uint8_t)code;
	if (i2c_write_reg(fd, BQ25601_REG_IINDPM, next) < 0)
		return -1;
	now = BQ25601_IIN_OFFSET_MA + code * BQ25601_IIN_STEP_MA;
	fprintf(stderr, "bq25601: IINDPM %d mA\n", now);
	return 1;
}

int main(void)
{
	int bus = -1;
	int fd = -1;
	int i2c_down = 0;

	signal(SIGTERM, on_signal);
	signal(SIGINT, on_signal);

	while (!stop && bus < 0) {
		bus = find_bus();
		if (bus < 0)
			sleep(1);
	}
	if (stop)
		return 0;

	while (!stop && fd < 0) {
		fd = open_bus(bus);
		if (fd < 0)
			sleep(1);
	}
	if (fd < 0)
		return 0;

	while (!stop) {
		int ma = BQ25601_IIN_SAFE_MA;

		if (udc_configured())
			ma = BQ25601_IIN_NEG_MA;

		if (hold_iindpm(fd, ma) < 0) {
			if (!i2c_down)
				fprintf(stderr, "bq25601: i2c failed\n");
			i2c_down = 1;
		} else {
			i2c_down = 0;
		}
		sleep(1);
	}

	close(fd);
	return 0;
}
