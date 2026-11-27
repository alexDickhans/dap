#include "draw.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

struct dap_drm *dap_drm_open(void);
void dap_drm_close(struct dap_drm *d);

struct dap_drm {
	int fd;
	uint32_t fb;
	uint32_t handle;
	uint32_t conn;
	uint32_t crtc;
	uint32_t pitch;
	uint64_t size;
	int w;
	int h;
	uint32_t *map;
	drmModeModeInfo mode;
};

static int pick_card(struct dap_drm *d)
{
	int n;

	for (n = 0; n < 4; n++) {
		char path[32];
		drmModeRes *res;
		int fd;

		snprintf(path, sizeof path, "/dev/dri/card%d", n);
		fd = open(path, O_RDWR | O_CLOEXEC);
		if (fd < 0)
			continue;
		res = drmModeGetResources(fd);
		if (res && res->count_connectors > 0) {
			d->fd = fd;
			drmModeFreeResources(res);
			fprintf(stderr, "dap-ui: drm %s\n", path);
			return 0;
		}
		if (res)
			drmModeFreeResources(res);
		close(fd);
	}
	return -1;
}

struct dap_drm *dap_drm_open(void)
{
	struct dap_drm *d;
	drmModeRes *res;
	drmModeConnector *conn = NULL;
	drmModeEncoder *enc = NULL;
	struct drm_mode_create_dumb creq;
	struct drm_mode_map_dumb mreq;
	int i;
	uint32_t crtc = 0;

	d = calloc(1, sizeof *d);
	if (!d)
		return NULL;
	d->fd = -1;
	if (pick_card(d) < 0) {
		fprintf(stderr, "dap-ui: no DRM card (panel is not enabled yet)\n");
		free(d);
		return NULL;
	}
	res = drmModeGetResources(d->fd);
	if (!res)
		goto fail;
	for (i = 0; i < res->count_connectors; i++) {
		drmModeConnector *c = drmModeGetConnector(d->fd, res->connectors[i]);

		if (!c)
			continue;
		if (c->connection == DRM_MODE_CONNECTED && c->count_modes > 0) {
			conn = c;
			break;
		}
		drmModeFreeConnector(c);
	}
	if (!conn) {
		drmModeFreeResources(res);
		fprintf(stderr, "dap-ui: no connected DRM output\n");
		goto fail;
	}
	if (conn->encoder_id)
		enc = drmModeGetEncoder(d->fd, conn->encoder_id);
	if (!enc) {
		for (i = 0; i < conn->count_encoders && !enc; i++)
			enc = drmModeGetEncoder(d->fd, conn->encoders[i]);
	}
	if (!enc) {
		drmModeFreeConnector(conn);
		drmModeFreeResources(res);
		goto fail;
	}
	crtc = enc->crtc_id;
	if (!crtc) {
		for (i = 0; i < res->count_crtcs; i++) {
			if (enc->possible_crtcs & (1u << i)) {
				crtc = res->crtcs[i];
				break;
			}
		}
	}
	drmModeFreeEncoder(enc);
	if (!crtc) {
		drmModeFreeConnector(conn);
		drmModeFreeResources(res);
		goto fail;
	}
	d->mode = conn->modes[0];
	for (i = 0; i < conn->count_modes; i++) {
		if (conn->modes[i].hdisplay == DAP_W &&
		    conn->modes[i].vdisplay == DAP_H) {
			d->mode = conn->modes[i];
			break;
		}
	}
	d->conn = conn->connector_id;
	d->crtc = crtc;
	d->w = d->mode.hdisplay;
	d->h = d->mode.vdisplay;
	drmModeFreeConnector(conn);
	drmModeFreeResources(res);

	memset(&creq, 0, sizeof creq);
	creq.width = (uint32_t)d->w;
	creq.height = (uint32_t)d->h;
	creq.bpp = 32;
	if (ioctl(d->fd, DRM_IOCTL_MODE_CREATE_DUMB, &creq) < 0)
		goto fail;
	d->handle = creq.handle;
	d->pitch = creq.pitch;
	d->size = creq.size;
	if (drmModeAddFB(d->fd, (uint32_t)d->w, (uint32_t)d->h, 24, 32,
			 creq.pitch, creq.handle, &d->fb))
		goto fail;
	memset(&mreq, 0, sizeof mreq);
	mreq.handle = creq.handle;
	if (ioctl(d->fd, DRM_IOCTL_MODE_MAP_DUMB, &mreq) < 0)
		goto fail;
	d->map = mmap(NULL, creq.size, PROT_READ | PROT_WRITE, MAP_SHARED,
		      d->fd, (off_t)mreq.offset);
	if (d->map == MAP_FAILED) {
		d->map = NULL;
		goto fail;
	}
	memset(d->map, 0, creq.size);
	if (drmModeSetCrtc(d->fd, d->crtc, d->fb, 0, 0, &d->conn, 1, &d->mode)) {
		fprintf(stderr, "dap-ui: drmModeSetCrtc: %s\n", strerror(errno));
		goto fail;
	}
	fprintf(stderr, "dap-ui: crtc %ux%u (ui is %dx%d)\n",
		d->mode.hdisplay, d->mode.vdisplay, DAP_W, DAP_H);
	return d;
fail:
	dap_drm_close(d);
	return NULL;
}

void dap_drm_close(struct dap_drm *d)
{
	if (!d)
		return;
	if (d->map && d->size)
		munmap(d->map, d->size);
	if (d->fb)
		drmModeRmFB(d->fd, d->fb);
	if (d->handle) {
		struct drm_mode_destroy_dumb dreq;

		memset(&dreq, 0, sizeof dreq);
		dreq.handle = d->handle;
		ioctl(d->fd, DRM_IOCTL_MODE_DESTROY_DUMB, &dreq);
	}
	if (d->fd >= 0)
		close(d->fd);
	free(d);
}

void dap_drm_present(struct dap_drm *d, const uint32_t *fb, int w, int h)
{
	int ox, oy, y, copy_w;

	if (!d || !d->map)
		return;
	ox = (d->w - w) / 2;
	oy = (d->h - h) / 2;
	if (ox < 0)
		ox = 0;
	if (oy < 0)
		oy = 0;
	memset(d->map, 0, d->size);
	copy_w = w;
	if (ox + copy_w > d->w)
		copy_w = d->w - ox;
	for (y = 0; y < h; y++) {
		uint8_t *dst;

		if (oy + y >= d->h)
			break;
		dst = (uint8_t *)d->map + (size_t)(oy + y) * d->pitch +
		      (size_t)ox * 4u;
		memcpy(dst, fb + y * w, (size_t)copy_w * 4u);
	}
}
