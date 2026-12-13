#ifndef DAP_DRAW_H
#define DAP_DRAW_H

#include <stdint.h>

#define DAP_W 640
#define DAP_H 480

/* FleshAndBones.cfg colors. Theme bitmaps are not used. */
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
	int tab; /* 0 files, 1 search */
	int batt; /* 0 .. 100, or -1 when the gauge file is missing */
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
	int volume; /* 0 .. DAP_VOL_MAX. 100 is 0 dB, 0 is code 102. */
	int peak_l; /* 0 .. 100, left. From /run/dap-peak. */
	int peak_r;
	const uint32_t *art; /* 0xRRGGBB, or NULL for no box */
	int art_w;
	int art_h;
	int batt; /* 0 .. 100, or -1 when the gauge file is missing */
};

#define DAP_VOL_MAX 100

void dap_draw_list(uint32_t *fb, const struct dap_list_view *view);
void dap_draw_wps(uint32_t *fb, const struct dap_wps_view *view);

/* Register 15/16 code. 0 is 0 dB, 102 is -51 dB. */
int dap_vol_code(int step);

#endif
