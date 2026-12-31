/* The rows of src/film.c as spans of the engine: docs/engine.md. A span is a texture of one colour, white, and the light on it runs evenly from one grey to another. After Garden's src/engine.c (e242b08) */
#include "engine.h"

enum { MODE_16BIT = 4, MODE_CLAMP = 0x100 };
/* The engine cuts off the low bits of 565, and the highest grey of the fewer bits is white. So half a step is added to black, and less and less above it */
enum { BLACK = 3 << 8, WHITE = 253 << 8 };

static Span *span; static u16 *row;
static u32 white, at_; static int pitch_, from_, fine;

int engine_open(const void *dat, u32 size, void *memory, void *texture)
{
	u8 *const w = texture; int i;
	span = (Span *)((u8 *)memory + FILM_MEMORY); row = (u16 *)(span + FEWSPANS);
	for (i = 0; i < ENGINE_TEXTURE; i++) w[i] = i & 4 ? 0 : 255;
	white = SEES(w);
	return film_open(dat, size, memory);
}
#ifdef HOST
#include "../tools/honig/model.h"
u8 *seen_mem;
float engine_clocks; int engine_spans, engine_pixels, engine_idle;
static mag engine;
#define ML(r, v) (engine_idle ? (void)0 : mag_write(&engine, 0xdff200 + (r), v, 4))
#define MW(r, v) (engine_idle ? (void)0 : mag_write(&engine, 0xdff200 + (r), v, 2))
#define STATUS 0
/* Clocks of a span, measured on the board (Masagin, docs/board.md, CardCost): a line through its figures, and on below 8 pixels, where nothing was measured */
static void count(int n)
{
	static const float at[5][2] = { { 0, 17.1f }, { 8, 24.2f }, { 32, 45.4f }, { 128, 174.7f }, { 640, 869 } };
	int i = 0;
	while (i < 3 && n > at[i + 1][0]) i++;
	engine_clocks += at[i][1] + (n - at[i][0]) * (at[i + 1][1] - at[i][1]) / (at[i + 1][0] - at[i][0]);
	engine_spans++; engine_pixels += n;
}
#else
#define ML(r, v) (*(volatile u32 *)(0xdff200 + (r)) = (v))
#define MW(r, v) (*(volatile u16 *)(0xdff200 + (r)) = (v))
#define STATUS (*(volatile u16 *)0xdff264)
#define count(n) ((void)0)
#endif
/* While the engine works each store to memory goes all the way there, and the next job waits for it: so nothing is stored here but registers (tools/enginecheck.py looks) */
static __attribute__((noinline)) int draw_rows(int from, int to_row)
{
	const u16 *r = row + from; const Span *s = span + *r++; const u16 *const last_row = row + to_row + 1;
	const int pitch = pitch_; u32 at = at_ + from * pitch;
	int n = 4000000;                        /* looks at the engine: 0.3 s at least, and a picture takes it 0.03 */
	MW(0x66, 2); ML(0x68, 0); ML(0x6c, 0);
	ML(0x50, white); ML(0x60, 5 << 16 | MODE_16BIT | MODE_CLAMP); ML(0x84, 0xffffff); ML(0x70, 0); ML(0x74, 0); ML(0x78, 0); ML(0x7c, 0);
	do {
		const Span *const last = span + *r; u32 to = at;
		do {
			u32 light = *s; int len = light >> 16 & 127;
			if (!len) { len = light & 0xffff; light &= 0xffff0000; }
			ML(0x54, to); ML(0x80, light); MW(0x5e, len); count(len); to += 2 * len;
		} while (++s != last);
		at += pitch;
	} while (++r != last_row);
	while (STATUS & 1) if (!--n) return 0;
	return 1;
}
/* a crowded picture's lists do not stay in the cache: so they are drawn in parts */
static void part(int from, int to)
{
	if (to == H) from_ = from;
#ifndef NO_ENGINE                               /* tools/bench, where there is none */
	else if (fine) fine = draw_rows(from, to);
#endif
}
void engine_picture(float time, u32 at, int pitch)
{
	at_ = at; pitch_ = pitch; fine = 1;
#ifdef HOST
	engine.mem = seen_mem; engine.base = SEEN_AT; engine.bytes = SEEN_BYTES;
	engine_clocks = engine_spans = engine_pixels = 0;
#endif
	film_picture(time < 0 ? 0 : (int)(time * FILM_RATE + .5f), BLACK, WHITE, span, row, part);
}
int engine_run(void) { return fine && draw_rows(from_, H); }
