#include "draw.h"
#include "font5x7.h"

#include <stdio.h>
#include <string.h>

static void fill(uint32_t *fb, int x, int y, int w, int h, uint32_t color)
{
	int x0, y0, x1, y1, yy;

	if (w <= 0 || h <= 0)
		return;
	x0 = x < 0 ? 0 : x;
	y0 = y < 0 ? 0 : y;
	x1 = x + w;
	y1 = y + h;
	if (x1 > DAP_W)
		x1 = DAP_W;
	if (y1 > DAP_H)
		y1 = DAP_H;
	for (yy = y0; yy < y1; yy++) {
		uint32_t *row = fb + yy * DAP_W;
		int xx;

		for (xx = x0; xx < x1; xx++)
			row[xx] = color;
	}
}

static void glyph(uint32_t *fb, int x, int y, int scale, uint32_t color, int ch)
{
	const uint8_t *g;
	int row, col;

	if (ch < 32 || ch > 126)
		ch = '?';
	g = dap_font5x7[ch - 32];
	for (row = 0; row < 7; row++) {
		for (col = 0; col < 5; col++) {
			if (g[row] & (1u << (4 - col)))
				fill(fb, x + col * scale, y + row * scale,
				     scale, scale, color);
		}
	}
}

static int text_width(const char *s, int scale)
{
	return (int)strlen(s) * 6 * scale;
}

static void text(uint32_t *fb, int x, int y, int scale, uint32_t color,
		 const char *s, int xmax)
{
	for (; s && *s; s++) {
		if (x + 5 * scale > xmax)
			return;
		glyph(fb, x, y, scale, color, (unsigned char)*s);
		x += 6 * scale;
	}
}

static void text_right(uint32_t *fb, int right, int y, int scale,
		       uint32_t color, const char *s, int xmin)
{
	int w = text_width(s, scale);
	int x = right - w;

	if (x < xmin)
		x = xmin;
	text(fb, x, y, scale, color, s, right);
}

static void text_center(uint32_t *fb, int cx, int y, int scale,
			 uint32_t color, const char *s)
{
	int w = text_width(s, scale);

	text(fb, cx - w / 2, y, scale, color, s, cx + w / 2);
}

static void clear(uint32_t *fb)
{
	fill(fb, 0, 0, DAP_W, DAP_H, DAP_COL_BG);
}

/* RepSOC percent. Negative means the sysfs file was not there. */
static void batt_pct(uint32_t *fb, int pct)
{
	char buf[8];

	if (pct < 0 || pct > 100)
		return;
	snprintf(buf, sizeof buf, "%d%%", pct);
	text_right(fb, 616, 8, 2, DAP_COL_FG, buf, 400);
}

void dap_draw_list(uint32_t *fb, const struct dap_list_view *view)
{
	int i;
	uint32_t path_col = view->tab ? DAP_COL_FG : DAP_COL_MUTED;

	clear(fb);
	batt_pct(fb, view->batt);
	text(fb, 24, 8, 2, view->tab ? DAP_COL_MUTED : DAP_COL_FG, "files", 200);
	text(fb, 108, 8, 2, view->tab ? DAP_COL_FG : DAP_COL_MUTED, "search", 320);
	text(fb, 24, 36, 2, path_col, view->path ? view->path : "", 616);
	fill(fb, 24, 58, 592, 1, DAP_COL_BAR);
	for (i = 0; i < view->nrows && i < 10; i++) {
		uint32_t color = (i == view->selected) ? DAP_COL_TEXT : DAP_COL_FG;
		int y = 70 + i * 38;

		text(fb, 24, y, 2, color, view->rows[i] ? view->rows[i] : "", 616);
	}
}

static void format_time(char *buf, int n, int ms)
{
	int s, m;

	if (ms < 0)
		ms = 0;
	s = ms / 1000;
	m = s / 60;
	s %= 60;
	snprintf(buf, n, "%d:%02d", m, s);
}

static void blit_art(uint32_t *fb, int dx, int dy, int dw, int dh,
		    const uint32_t *src, int sw, int sh)
{
	int fit_w, fit_h, ox, oy, x, y;

	if (!src || sw < 1 || sh < 1 || dw < 1 || dh < 1)
		return;
	if ((long)sw * dh >= (long)sh * dw) {
		fit_w = dw;
		fit_h = (int)((long)sh * dw / sw);
	} else {
		fit_h = dh;
		fit_w = (int)((long)sw * dh / sh);
	}
	if (fit_w < 1)
		fit_w = 1;
	if (fit_h < 1)
		fit_h = 1;
	ox = dx + (dw - fit_w) / 2;
	oy = dy + (dh - fit_h) / 2;
	for (y = 0; y < fit_h; y++) {
		int sy = (int)((long)y * sh / fit_h);
		uint32_t *row = fb + (oy + y) * DAP_W + ox;

		if (sy >= sh)
			sy = sh - 1;
		for (x = 0; x < fit_w; x++) {
			int sx = (int)((long)x * sw / fit_w);

			if (sx >= sw)
				sx = sw - 1;
			row[x] = src[sy * sw + sx] & 0xffffffu;
		}
	}
}

/* peak.bmp times 2. Four rows: 0, 3, 6, 9. A dot where x % 3 == 1.
 * #efcc02. The backdrop bitmap is empty, so the rest stays black.
 */
static void peakbar(uint32_t *fb, int x, int y, int w, int h, int num, int den)
{
	int tw, lit, tx, ty;

	tw = w / 2;
	if (tw < 1 || h < 2 || den <= 0 || num <= 0)
		return;
	if (num > den)
		num = den;
	lit = (int)((long)tw * num / den);
	for (ty = 0; ty < h / 2; ty += 3) {
		for (tx = 1; tx < lit; tx += 3)
			fill(fb, x + tx * 2, y + ty * 2, 2, 2, DAP_COL_FG);
	}
}

/* progressbar.bmp over the backdrop, times 2. Viewport fg is #5d5d5d.
 * Even rows are solid lines for the lit part and dots after it.
 * Volume uses this same bar.
 */
static void progbar(uint32_t *fb, int x, int y, int w, int h, int num, int den)
{
	int tw, th, lit, tx, ty;

	tw = w / 2;
	th = h / 2;
	if (tw < 1 || th < 1)
		return;
	if (den <= 0 || num <= 0)
		lit = 0;
	else {
		if (num > den)
			num = den;
		lit = (int)((long)tw * num / den);
	}
	for (ty = 0; ty < th; ty += 2) {
		int phase = ((ty / 2) & 1) ? 0 : 2;

		for (tx = 0; tx < tw; tx++) {
			if (tx >= lit && (tx & 3) != phase)
				continue;
			fill(fb, x + tx * 2, y + ty * 2, 2, 2, DAP_COL_BAR);
		}
	}
}

/* Step 100 is code 0 (0 dB). Step 0 is code 102 (-51 dB).
 * Registers 15 and 16, 0x00 is 0 dB, 0.5 dB steps.
 */
int dap_vol_code(int step)
{
	if (step < 0)
		step = 0;
	if (step > DAP_VOL_MAX)
		step = DAP_VOL_MAX;
	return (102 * (100 - step) + 50) / 100;
}

void dap_draw_wps(uint32_t *fb, const struct dap_wps_view *view)
{
	char left[16], mid[16], right[16];
	int count = view->count > 0 ? view->count : 1;

	/* FleshAndBones.wps viewports times 2 (320x240).
	 * Our font, not ProFont. Cover pixels or no box.
	 * Peaks are 0-100, yellow dots. Progress and volume share the gray bar.
	 */
	clear(fb);
	batt_pct(fb, view->batt);
	text(fb, 40, 60, 4, DAP_COL_TEXT, view->title ? view->title : "", 600);
	text(fb, 40, 108, 3, DAP_COL_MUTED, view->artist ? view->artist : "", 600);
	text(fb, 40, 168, 2, DAP_COL_MUTED, view->album ? view->album : "", 420);
	text(fb, 40, 230, 2, DAP_COL_MUTED,
	     view->transport ? view->transport : "", 200);

	if (view->art && view->art_w > 0 && view->art_h > 0)
		blit_art(fb, 440, 170, 160, 160, view->art, view->art_w, view->art_h);

	peakbar(fb, 40, 280, 360, 20, view->peak_l, 100);
	peakbar(fb, 40, 310, 360, 20, view->peak_r, 100);

	if (view->show_volume) {
		int tenths;

		progbar(fb, 40, 370, 562, 34, view->volume, DAP_VOL_MAX);
		/* Step 100 is 0 dB, step 0 is -51 dB. Softvol stays 0 dB.
		 * The register code is dap_vol_code(), not this tenths line.
		 */
		tenths = (51 * (DAP_VOL_MAX - view->volume) * 10 + DAP_VOL_MAX / 2)
			 / DAP_VOL_MAX;
		if (tenths <= 0)
			snprintf(mid, sizeof mid, "0 dB");
		else
			snprintf(mid, sizeof mid, "-%d.%d dB", tenths / 10,
				 tenths % 10);
		snprintf(right, sizeof right, "%d/%d", view->volume, DAP_VOL_MAX);
		text(fb, 40, 414, 2, DAP_COL_FG, "VOL", 200);
		text_center(fb, 40 + 562 / 2, 414, 2, DAP_COL_MUTED, mid);
		text_right(fb, 602, 414, 2, DAP_COL_FG, right, 400);
		return;
	}

	progbar(fb, 40, 370, 562, 34, view->elapsed_ms, view->duration_ms);
	format_time(left, sizeof left, view->elapsed_ms);
	format_time(right, sizeof right, view->duration_ms);
	snprintf(mid, sizeof mid, "%d/%d", view->index, count);
	text(fb, 40, 414, 2, DAP_COL_MUTED, left, 200);
	text(fb, 280, 414, 2, DAP_COL_MUTED, mid, 400);
	text_right(fb, 602, 414, 2, DAP_COL_MUTED, right, 420);
}
