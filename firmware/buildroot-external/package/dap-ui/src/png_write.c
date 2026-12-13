#include "draw.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static uint32_t crc_table[256];
static int crc_ready;

static void crc_init(void)
{
	uint32_t i;

	for (i = 0; i < 256; i++) {
		uint32_t c = i;
		int k;

		for (k = 0; k < 8; k++)
			c = (c & 1) ? (0xedb88320u ^ (c >> 1)) : (c >> 1);
		crc_table[i] = c;
	}
	crc_ready = 1;
}

static uint32_t crc32_png(const unsigned char *buf, size_t len)
{
	uint32_t c = 0xffffffffu;
	size_t i;

	for (i = 0; i < len; i++)
		c = crc_table[(c ^ buf[i]) & 0xff] ^ (c >> 8);
	return c ^ 0xffffffffu;
}

static void put_be32(unsigned char *p, uint32_t v)
{
	p[0] = (unsigned char)(v >> 24);
	p[1] = (unsigned char)(v >> 16);
	p[2] = (unsigned char)(v >> 8);
	p[3] = (unsigned char)v;
}

static int chunk(FILE *f, const char *type, const unsigned char *data, uint32_t len)
{
	unsigned char lenb[4], cb[4];
	unsigned char *tmp;
	uint32_t c;

	put_be32(lenb, len);
	if (fwrite(lenb, 1, 4, f) != 4)
		return -1;
	if (fwrite(type, 1, 4, f) != 4)
		return -1;
	if (len && fwrite(data, 1, len, f) != len)
		return -1;
	tmp = malloc(4u + len);
	if (!tmp)
		return -1;
	memcpy(tmp, type, 4);
	if (len)
		memcpy(tmp + 4, data, len);
	c = crc32_png(tmp, 4u + len);
	free(tmp);
	put_be32(cb, c);
	return fwrite(cb, 1, 4, f) == 4 ? 0 : -1;
}

int dap_write_png(const char *path, const uint32_t *px, int w, int h)
{
	size_t stride = 1u + (size_t)w * 3u;
	size_t raw_len = stride * (size_t)h;
	unsigned char *raw;
	unsigned char *zbuf;
	uLongf zlen;
	FILE *f;
	unsigned char ihdr[13];
	int y, x;
	static const unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };

	if (!crc_ready)
		crc_init();
	raw = malloc(raw_len);
	if (!raw)
		return -1;
	for (y = 0; y < h; y++) {
		unsigned char *row = raw + (size_t)y * stride;

		row[0] = 0;
		for (x = 0; x < w; x++) {
			uint32_t p = px[y * w + x];

			row[1 + x * 3] = (unsigned char)((p >> 16) & 255);
			row[2 + x * 3] = (unsigned char)((p >> 8) & 255);
			row[3 + x * 3] = (unsigned char)(p & 255);
		}
	}
	zlen = compressBound(raw_len);
	zbuf = malloc(zlen);
	if (!zbuf || compress(zbuf, &zlen, raw, raw_len) != Z_OK) {
		free(raw);
		free(zbuf);
		return -1;
	}
	f = fopen(path, "wb");
	if (!f) {
		free(raw);
		free(zbuf);
		return -1;
	}
	if (fwrite(sig, 1, 8, f) != 8) {
		fclose(f);
		free(raw);
		free(zbuf);
		return -1;
	}
	put_be32(ihdr, (uint32_t)w);
	put_be32(ihdr + 4, (uint32_t)h);
	ihdr[8] = 8;
	ihdr[9] = 2;
	ihdr[10] = 0;
	ihdr[11] = 0;
	ihdr[12] = 0;
	if (chunk(f, "IHDR", ihdr, 13) ||
	    chunk(f, "IDAT", zbuf, (uint32_t)zlen) ||
	    chunk(f, "IEND", NULL, 0)) {
		fclose(f);
		free(raw);
		free(zbuf);
		return -1;
	}
	fclose(f);
	free(raw);
	free(zbuf);
	return 0;
}
