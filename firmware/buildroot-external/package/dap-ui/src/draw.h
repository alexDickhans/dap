#ifndef DAP_DRAW_H
#define DAP_DRAW_H

#include <stdint.h>

#define DAP_W 640
#define DAP_H 480

/* FleshAndBones.cfg colors. Bitmaps from that theme are not used. */
#define DAP_COL_BG 0x000000u
#define DAP_COL_FG 0xefcc02u
#define DAP_COL_TEXT 0xffffffu
#define DAP_COL_MUTED 0x9c9e9cu
#define DAP_COL_BAR 0x5d5d5du

struct dap_list_view {
	const char *path;
	const char *const *rows;
	int nrows;
	int selected; /* index into the visible window, or -1 */
};

struct dap_wps_view {
	const char *title;
	const char *artist;
	const char *album;
	const char *transport; /* "play" or "pause" */
	int elapsed_ms;
	int duration_ms;
	int index; /* 1-based, 0 if none */
	int count;
	int show_volume;
	int volume; /* 0 .. DAP_VOL_MAX, not dB */
};

#define DAP_VOL_MAX 40

void dap_draw_list(uint32_t *fb, const struct dap_list_view *view);
void dap_draw_wps(uint32_t *fb, const struct dap_wps_view *view);

#endif
