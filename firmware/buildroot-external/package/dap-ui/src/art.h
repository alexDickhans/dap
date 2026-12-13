#ifndef DAP_ART_H
#define DAP_ART_H

#include <stdint.h>

/* 0 and a malloc'd 0xRRGGBB buffer, or -1. A .ppm path is read as
 * PPM. Anything else is probed: embedded picture, then cover.jpg,
 * folder.jpg, cover.png beside the file.
 */
int dap_art_load(const char *path, uint32_t **px, int *w, int *h);

struct dap_tags {
	char title[56];
	char artist[56];
	char album[56];
	int duration_ms;
};

/* 0 when ffprobe exits 0. Empty strings are tags the file did not have.
 * ffprobe is already on the image. Duration is the format length.
 */
int dap_probe_tags(const char *path, struct dap_tags *tags);

#endif
