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

static void clear(uint32_t *fb)
{
	fill(fb, 0, 0, DAP_W, DAP_H, DAP_COL_BG);
}

void dap_draw_list(uint32_t *fb, const struct dap_list_view *view)
{
	int i;

	clear(fb);
	text(fb, 24, 28, 2, DAP_COL_MUTED, view->path ? view->path : "", 616);
	fill(fb, 24, 58, 592, 1, DAP_COL_BAR);
	for (i = 0; i < view->nrows && i < 10; i++) {
		uint32_t color = (i == view->selected) ? DAP_COL_TEXT : DAP_COL_FG;
		int y = 72 + i * 38;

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

static void hbar(uint32_t *fb, int x, int y, int w, int h, int num, int den)
{
	int inner, fill_w;

	fill(fb, x, y, w, h, DAP_COL_BAR);
	if (den <= 0 || num <= 0)
		return;
	if (num > den)
		num = den;
	inner = w - 4;
	if (inner < 1)
		return;
	fill_w = (int)((long)inner * num / den);
	fill(fb, x + 2, y + 2, fill_w, h - 4, DAP_COL_FG);
}

void dap_draw_wps(uint32_t *fb, const struct dap_wps_view *view)
{
	char left[16], mid[16], right[16];
	int count = view->count > 0 ? view->count : 1;

	/*
	 * Positions are the FleshAndBones.wps viewports (320x240)
	 * multiplied by 2. The font is ours, so the glyphs are not
	 * the theme's ProFont sizes. Album art is a box: there is
	 * no picture. Peak bars are not fed by PCM.
	 */
	clear(fb);
	text(fb, 40, 60, 4, DAP_COL_TEXT, view->title ? view->title : "", 600);
	text(fb, 40, 108, 3, DAP_COL_MUTED, view->artist ? view->artist : "", 600);
	text(fb, 40, 168, 2, DAP_COL_MUTED, view->album ? view->album : "", 420);
	text(fb, 40, 230, 2, DAP_COL_MUTED,
	     view->transport ? view->transport : "", 200);

	fill(fb, 440, 170, 160, 160, DAP_COL_BG);
	fill(fb, 440, 170, 160, 1, DAP_COL_MUTED);
	fill(fb, 440, 329, 160, 1, DAP_COL_MUTED);
	fill(fb, 440, 170, 1, 160, DAP_COL_MUTED);
	fill(fb, 599, 170, 1, 160, DAP_COL_MUTED);
	text(fb, 492, 220, 2, DAP_COL_MUTED, "art", 590);
	text(fb, 486, 246, 2, DAP_COL_MUTED, "TBD", 590);

	hbar(fb, 40, 280, 360, 20, 62, 100);
	hbar(fb, 40, 310, 360, 20, 41, 100);

	if (view->show_volume) {
		hbar(fb, 40, 370, 562, 34, view->volume, DAP_VOL_MAX);
		snprintf(right, sizeof right, "%d", view->volume);
		text(fb, 40, 414, 2, DAP_COL_FG, "VOL", 200);
		text_right(fb, 602, 414, 2, DAP_COL_FG, right, 400);
		return;
	}

	hbar(fb, 40, 370, 562, 34, view->elapsed_ms, view->duration_ms);
	format_time(left, sizeof left, view->elapsed_ms);
	format_time(right, sizeof right, view->duration_ms);
	snprintf(mid, sizeof mid, "%d/%d", view->index, count);
	text(fb, 40, 414, 2, DAP_COL_MUTED, left, 200);
	text(fb, 280, 414, 2, DAP_COL_MUTED, mid, 400);
	text_right(fb, 602, 414, 2, DAP_COL_MUTED, right, 420);
}
