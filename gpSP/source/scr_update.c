#include <stdint.h>
#include <string.h>
#include "syscode.h"
#include "common.h"

extern uint16_t *framebuf;

#define GBA_W GBA_SCREEN_WIDTH
#define GBA_H GBA_SCREEN_HEIGHT
#define GBA_P GBA_SCREEN_PITCH

/* Rounded average of two RGB565 pixels (snes9x 16-bit scaler style). */
static inline uint16_t avg565(uint16_t a, uint16_t b) {
	unsigned r = ((a >> 11) + (b >> 11) + 1) >> 1;
	unsigned g = (((a >> 5) & 0x3f) + ((b >> 5) & 0x3f) + 1) >> 1;
	unsigned bl = ((a & 0x1f) + (b & 0x1f) + 1) >> 1;
	return (uint16_t)(r << 11 | g << 5 | bl);
}

/* 240 -> 320 (4/3), snes9x 5x4d4 style: one averaged pixel per group. */
static void hscale_4x3(uint16_t *d, const uint16_t *s) {
	int n = GBA_W / 3;
	do {
		uint16_t a = s[0], b = s[1], c = s[2];
		d[0] = a;
		d[1] = avg565(a, b);
		d[2] = b;
		d[3] = c;
		s += 3; d += 4;
	} while (--n);
}

/* 240x160 -> 240x160 */
static void scr_update_1d1(uint16_t *d, const uint16_t *s) {
#ifdef FB_ALIAS
	if (sys_data.scaler == 0) return; /* FB_ALIAS: gba_screen_pixels == framebuf */
#endif
	int y;
	for (y = 0; y < GBA_H; y++)
		memcpy(d + y * GBA_W, s + y * GBA_P, GBA_W * sizeof(uint16_t));
}

/* 240x160 -> 320x160 (wide, 1:1 vertical) */
static void scr_update_wide(uint16_t *d, const uint16_t *s) {
	int y;
	for (y = 0; y < GBA_H; y++)
		hscale_4x3(d + y * 320, s + y * GBA_P);
}

/* 240x160 -> 320x240 (4/3 horizontal, 3/2 vertical) */
static void scr_update_full(uint16_t *d, const uint16_t *s) {
	uint16_t tmp[GBA_W];
	int x, y;
	for (y = 0; y < GBA_H; y += 2) {
		const uint16_t *r0 = s + y * GBA_P;
		const uint16_t *r1 = s + (y + 1) * GBA_P;
		hscale_4x3(d, r0);
		for (x = 0; x < GBA_W; x++)
			tmp[x] = avg565(r0[x], r1[x]);
		hscale_4x3(d + 320, tmp);
		hscale_4x3(d + 640, r1);
		d += 960;
	}
}

/* 240x160 -> 240x320 (2x vertical) */
static void scr_update_2x(uint16_t *d, const uint16_t *s) {
	int y;
	for (y = 0; y < GBA_H; y++) {
		const uint16_t *r = s + y * GBA_P;
		memcpy(d, r, GBA_W * sizeof(uint16_t));
		memcpy(d + GBA_W, r, GBA_W * sizeof(uint16_t));
		d += GBA_W * 2;
	}
}

/* 240x160 -> 320x213, uniform 4/3 on both axes (correct 3:2 aspect) */
static void scr_update_uniform(uint16_t *d, const uint16_t *s) {
	static uint16_t xidx[320];
	static uint16_t yidx[213];
	static int init = 0;
	int x, y;
	if (!init) {
		for (x = 0; x < 320; x++) xidx[x] = x * 3 / 4;
		for (y = 0; y < 213; y++) yidx[y] = y * 3 / 4;
		init = 1;
	}
	for (y = 0; y < 213; y++) {
		const uint16_t *r = s + yidx[y] * GBA_P;
		uint16_t *o = d + y * 320;
		for (x = 0; x < 320; x++) o[x] = r[xidx[x]];
	}
}

typedef void (*scr_update_t)(uint16_t *d, const uint16_t *s);
static const scr_update_t scr_update_fn[] = {
	scr_update_1d1,		/* 0: 240x160 */
	scr_update_wide,	/* 1: 320x160 */
	scr_update_full,	/* 2: 320x240 */
	scr_update_2x,		/* 3: 240x320 */
	scr_update_uniform,	/* 4: 320x213 */
};

void scr_update(const uint16_t *src) {
	unsigned mode = sys_data.scaler;
	if (mode > 4) mode = 2;
	scr_update_fn[mode](framebuf, src);
}
