#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include "gc_video.h"
#include "gc_settings.h"
#include "gc_pad.h"

#define SRC_W 320 /* low resolution; high resolution is twice this */
#define ROW_WORDS (640 / 2)

static GXRModeObj *rmode;
static u32 *xfb[2];
static int back = 1, presented;
static u32 flip_retrace;
static int video_mode = GC_480I; /* what VI is set to now */

uint32_t gc_present_us;
volatile uint32_t gc_sound_us;

uint32_t GC_Micros(void)
{
	return (uint32_t)ticks_to_microsecs(gettime());
}

static GXRModeObj *mode_for(int mode)
{
	u32 tv = VIDEO_GetCurrentTvMode();
	const int hz50 = tv == VI_PAL || tv == VI_EURGB60;
	if (mode == GC_480I)
		return hz50 ? &TVEurgb60Hz480IntDf : &TVNtsc480IntDf;
	return hz50 ? &TVEurgb60Hz240Ds : &TVNtsc240Ds;
}

/* Both buffers are cleared: the black bars of the 1:1 mode are never written again. They were
 * allocated for 480 lines, the 240p modes use the first half. */
static void set_video_mode(int mode)
{
	VIDEO_SetBlack(true);
	VIDEO_Flush();
	VIDEO_WaitVSync();
	rmode = mode_for(mode);
	for (int i = 0; i < 2; i++)
		VIDEO_ClearFrameBuffer(rmode, xfb[i], COLOR_BLACK);
	VIDEO_Configure(rmode);
	VIDEO_SetBlack(false);
	VIDEO_Flush();
	VIDEO_WaitVSync();
	VIDEO_WaitVSync();
	video_mode = mode;
}

static void console(void)
{
	CON_Init(xfb[0], 20, 20, rmode->fbWidth, rmode->xfbHeight, rmode->fbWidth * VI_DISPLAY_PIX_SZ);
	VIDEO_SetNextFramebuffer(xfb[0]);
	VIDEO_SetBlack(false);
	VIDEO_Flush();
	VIDEO_WaitVSync();
}

void GC_VideoInit(void)
{
	VIDEO_Init();
	rmode = mode_for(GC_480I);
	VIDEO_Configure(rmode);
	for (int i = 0; i < 2; i++) {
		xfb[i] = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
		VIDEO_ClearFrameBuffer(rmode, xfb[i], COLOR_BLACK);
	}
	console();
	if (rmode->viTVMode & VI_NON_INTERLACE)
		VIDEO_WaitVSync();
}

static inline void yuv(u32 c, int *y, int *u, int *v)
{
	int r = (c >> 16) & 0xff, g = (c >> 8) & 0xff, b = c & 0xff;
	*y = (( 66 * r + 129 * g +  25 * b + 128) >> 8) + 16;
	*u = ((-38 * r -  74 * g + 112 * b + 128) >> 8) + 128;
	*v = ((112 * r -  94 * g -  18 * b + 128) >> 8) + 128;
}

#define WORD(y0, u, y1, v) ((u32)(y0) << 24 | (u32)(u) << 16 | (u32)(y1) << 8 | (u32)(v))

/* One source row becomes one XFB row: each source pixel is one word (two output pixels, Y U Y V). */
static void build_row(u32 *row, const u32 *src)
{
	if (!gc_settings.smooth && !gc_settings.crt) {
		u32 last = ~0u, out = 0;
		for (int x = 0; x < SRC_W; x++) {
			u32 c = src[x] & 0xffffff;
			if (c != last) {
				int y, u, v;
				yuv(c, &y, &u, &v);
				last = c;
				out = WORD(y, u, y, v);
			}
			row[x] = out;
		}
		return;
	}
	int y[SRC_W + 2], u[SRC_W + 2], v[SRC_W + 2];
	for (int x = 0; x < SRC_W; x++)
		yuv(src[x], &y[x + 1], &u[x + 1], &v[x + 1]);
	y[0] = y[1], u[0] = u[1], v[0] = v[1];
	y[SRC_W + 1] = y[SRC_W], u[SRC_W + 1] = u[SRC_W], v[SRC_W + 1] = v[SRC_W];
	for (int x = 1; x <= SRC_W; x++) {
		if (gc_settings.crt) {
			/* 3-tap Gauss (14/100/14 of 128) over the 640 output pixels, as in keen-gc */
			int y0 = (114 * y[x] + 14 * y[x - 1]) >> 7, y1 = (114 * y[x] + 14 * y[x + 1]) >> 7;
			int cu = (114 * u[x] + 7 * (u[x - 1] + u[x + 1])) >> 7;
			int cv = (114 * v[x] + 7 * (v[x - 1] + v[x + 1])) >> 7;
			row[x - 1] = WORD(y0, cu, y1, cv);
		} else {
			/* bilinear: the right output pixel is halfway to the next source pixel */
			row[x - 1] = WORD(y[x], (3 * u[x] + u[x + 1]) >> 2, (y[x] + y[x + 1]) >> 1, (3 * v[x] + v[x + 1]) >> 2);
		}
	}
}

/* 640x400: every source pixel is one output pixel. The conversion is cached per colour, there are
 * four times as many pixels and a frame rarely holds more than 256 different colours. */
static void build_row_hires(u32 *row, const u32 *src)
{
	static u32 key[1024], val[1024];
	static int ready;
	if (!ready) {
		memset(key, 0xff, sizeof(key));
		ready = 1;
	}
	u32 last0 = ~0u, last1 = ~0u, out = 0;
	for (int x = 0; x < ROW_WORDS; x++) {
		u32 pair[2] = { src[2 * x] & 0xffffff, src[2 * x + 1] & 0xffffff };
		if (pair[0] == last0 && pair[1] == last1) {
			row[x] = out;
			continue;
		}
		u32 c[2];
		for (int i = 0; i < 2; i++) {
			u32 h = (pair[i] ^ (pair[i] >> 7) ^ (pair[i] >> 14)) & 1023;
			if (key[h] != pair[i]) {
				int y, u, v;
				yuv(pair[i], &y, &u, &v);
				key[h] = pair[i];
				val[h] = (u32)y << 16 | (u32)u << 8 | (u32)v;
			}
			c[i] = val[h];
		}
		last0 = pair[0];
		last1 = pair[1];
		out = WORD(c[0] >> 16, (((c[0] >> 8) & 255) + ((c[1] >> 8) & 255)) >> 1,
		           c[1] >> 16, ((c[0] & 255) + (c[1] & 255)) >> 1);
		row[x] = out;
	}
}

static inline u32 dim_plain(u32 w)
{
	u32 y0 = (((w >> 24) - 16) * 5 >> 3) + 16, y1 = ((((w >> 8) & 255) - 16) * 5 >> 3) + 16;
	return y0 << 24 | (w & 0x00ff00ff) | y1 << 8;
}

/* the gap is 40% darker for dark pixels, bright pixels bloom into it (down to 20%) */
static inline u32 dim_crt(u32 w)
{
	u32 y0 = (w >> 24) - 16, y1 = ((w >> 8) & 255) - 16;
	u32 k0 = 256 - (102 - y0 * 51 / 219), k1 = 256 - (102 - y1 * 51 / 219);
	return ((y0 * k0 >> 8) + 16) << 24 | (w & 0x00ff00ff) | ((y1 * k1 >> 8) + 16) << 8;
}

static inline u32 average(u32 a, u32 b)
{
	return ((a >> 1) & 0x7f7f7f7f) + ((b >> 1) & 0x7f7f7f7f);
}

/* Palette lookup tables for the 8 bit path. In high resolution a word is lut_a[left] + lut_b[right]:
 * both luma values plus the halved chroma of each, so the sum is the average. */
static u32 lut_a[256], lut_b[256], lut_w[256], lut_argb[256];

static void set_palette(const u8 *pal)
{
	static u8 known[1024];
	static int ready;
	if (ready && !memcmp(known, pal, sizeof(known)))
		return;
	memcpy(known, pal, sizeof(known));
	ready = 1;
	for (int i = 0; i < 256; i++) {
		int y, u, v;
		lut_argb[i] = (u32)pal[4 * i] << 16 | (u32)pal[4 * i + 1] << 8 | pal[4 * i + 2];
		yuv(lut_argb[i], &y, &u, &v);
		lut_w[i] = WORD(y, u, y, v);
		lut_a[i] = WORD(y, u >> 1, 0, v >> 1);
		lut_b[i] = WORD(0, u >> 1, y, v >> 1);
	}
}

typedef struct {
	const u8 *pixels;
	int pitch, width, height, indexed;
} source_t;

static void make_row(u32 *row, const source_t *s, int y)
{
	const u8 *p = s->pixels + y * s->pitch;
	if (!s->indexed) {
		if (s->width > SRC_W)
			build_row_hires(row, (const u32 *)p);
		else
			build_row(row, (const u32 *)p);
	} else if (s->width > SRC_W) {
		for (int x = 0; x < ROW_WORDS; x++)
			row[x] = lut_a[p[2 * x]] + lut_b[p[2 * x + 1]];
	} else if (!gc_settings.smooth && !gc_settings.crt) {
		for (int x = 0; x < ROW_WORDS; x++)
			row[x] = lut_w[p[x]];
	} else {
		u32 argb[SRC_W];
		for (int x = 0; x < SRC_W; x++)
			argb[x] = lut_argb[p[x]];
		build_row(row, argb);
	}
}

/* Write a whole line through the cache: claim each cache line without reading it, fill, push it out. */
static inline void put_line(u32 *d, const u32 *s)
{
	for (int x = 0; x < ROW_WORDS; x += 8, d += 8, s += 8) {
		__asm__ volatile("dcbz 0,%0" : : "r"(d) : "memory");
		d[0] = s[0], d[1] = s[1], d[2] = s[2], d[3] = s[3];
		d[4] = s[4], d[5] = s[5], d[6] = s[6], d[7] = s[7];
		__asm__ volatile("dcbst 0,%0" : : "r"(d) : "memory");
	}
}

static void present(const source_t *s)
{
	static u32 rows[2][ROW_WORDS], line[ROW_WORDS];
	const int hires = s->width > SRC_W, height = s->height;

	/* the buffer we are about to fill is free once the previous flip has taken effect; waiting here
	 * instead of right after the flip lets the game work on the next frame in the meantime */
	while (VIDEO_GetRetraceCount() == flip_retrace)
		VIDEO_WaitVSync();

	if (video_mode != gc_settings.video)
		set_video_mode(gc_settings.video);
	const int progressive = video_mode != GC_480I;
	const int lines = video_mode == GC_240P_1TO1 ? 200 : rmode->xfbHeight;
	const int top = (rmode->xfbHeight - lines) / 2;

	const uint32_t start = GC_Micros();
	u32 *fb = (u32 *)MEM_K1_TO_K0(xfb[back]);

	make_row(rows[0], s, 0);
	for (int y = 0; y < height; y++) {
		u32 *cur = rows[y & 1], *next = rows[(y & 1) ^ 1];
		if (y < height - 1)
			make_row(next, s, y + 1);
		else
			memcpy(next, cur, sizeof(rows[0]));
		/* 200 or 400 rows -> 480 or 240 lines: the 4:3 picture of a VGA monitor. In 1:1 mode 200 lines. */
		int first = top + y * lines / height, last = top + (y + 1) * lines / height;
		/* more rows than lines (high resolution in 240p): mix this row into the next one */
		if (first == last && y < height - 1)
			for (int x = 0; x < ROW_WORDS; x++)
				next[x] = average(cur[x], next[x]);
		for (int l = first; l < last; l++) {
			/* scanlines follow the output line (2 of every 4), so both fields show the same */
			/* in 240p the CRT draws real scanlines itself */
			int dim = !progressive && (gc_settings.scanlines || gc_settings.crt) && (l & 2);
			int blend = gc_settings.smooth && !gc_settings.crt && l == last - 1 && (!hires || last - first > 1);
			const u32 *out = cur;
			if (dim || blend) {
				for (int x = 0; x < ROW_WORDS; x++) {
					u32 w = blend ? average(cur[x], next[x]) : cur[x];
					line[x] = !dim ? w : gc_settings.crt ? dim_crt(w) : dim_plain(w);
				}
				out = line;
			}
			put_line(fb + l * ROW_WORDS, out);
		}
	}
	__asm__ volatile("sync");
	gc_present_us = GC_Micros() - start;

	GC_RumbleUpdate();
	VIDEO_SetNextFramebuffer(xfb[back]);
	VIDEO_Flush();
	flip_retrace = VIDEO_GetRetraceCount();
	back ^= 1;
	presented = 1;
}

void GC_Present(const uint32_t *argb, int pitch_bytes, int width, int height)
{
	const source_t s = { (const u8 *)argb, pitch_bytes, width, height, 0 };
	present(&s);
}

void GC_PresentIndexed(const uint8_t *pixels, int pitch_bytes, int width, int height, const uint8_t *palette)
{
	const source_t s = { pixels, pitch_bytes, width, height, 1 };
	set_palette(palette);
	present(&s);
}

void GC_Trace(const char *msg)
{
	if (!presented)
		printf("  %s\n", msg);
	/* open and close every time: libfat only updates the card on close */
	FILE *f = fopen("wolf3d.log", "a");
	if (f) {
		struct mallinfo m = mallinfo();
		fprintf(f, "%s (heap used %u KB, free %u KB)\n", msg, m.uordblks / 1024,
		        (unsigned)(SYS_GetArena1Size() + m.fordblks) / 1024);
		fclose(f);
	}
}

void GC_Fatal(const char *msg)
{
	for (int i = 0; i < PAD_CHANMAX; i++)
		PAD_ControlMotor(i, PAD_MOTOR_STOP);
	if (video_mode != GC_480I)
		set_video_mode(GC_480I);
	VIDEO_ClearFrameBuffer(rmode, xfb[0], COLOR_BLACK);
	console();
	presented = 0;
	GC_Trace(msg);
	printf("\n  Press START to exit.\n");
	PAD_Init();
	for (;;) {
		PAD_ScanPads();
		for (int i = 0; i < PAD_CHANMAX; i++)
			if (PAD_ButtonsDown(i) & PAD_BUTTON_START)
				exit(1);
		VIDEO_WaitVSync();
	}
}
