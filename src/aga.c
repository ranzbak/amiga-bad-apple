/* The film for AGA: the rows of spans become bitplanes, 32 pixels at a time, and only the longs that this buffer does not show yet go to chip RAM: docs/aga.md. After Garden's src/aga.c (e242b08) */
#include "film_half.c"                  /* W and H are 320 and 240 here */
#include "aga.h"
#include "c2p.h"
_Static_assert((int)W == (int)AGA_W && (int)H == (int)AGA_H, "the size of the picture");

#ifndef GREYS                           /* tools/planes.py makes them */
#define GREYS 0, 1, 4, 7, 10, 15, 20, 25, 30, 35, 42, 49, 57, 66, 74, 83, 94, 105, 116, 127, 136, 147, 158, 169, 180, 191, 202, 213, 224, 237, 248, 255
#endif
const u8 aga_greys[1 << DEPTH] = { GREYS };
enum { BLACK = 128, WHITE = 255 << 8 };         /* the least that a span can have, and the most */
static u8 level[256]; static u32 fours[256];    /* the palette's nearest to each grey, and four pixels of it */
#ifdef HOST
int aga_mixed, aga_pixels;              /* cells of more than one colour, and pixels in ramps: tools/costs.py */
const int aga_depth = DEPTH;            /* tools/agacheck.py */
#define TALLY(what, n) (what += (n))
#else
#define TALLY(what, n) ((void)0)
#endif
static Buffer *to_; static Span *span; static u16 row[H + 1];

/* The cell with this place in was, and at in the planes, shows something else than d. code: as in was */
INLINE void put(u32 *was, int at, const u32 *d, u32 code)
{
	const u32 old = *was; int i;
	*was = code;
	for (i = 0; i < DEPTH; i++) if ((old | code) >= AGA_NEW || (old ^ code) >> i & 1) { to_->plane[i][at] = d[i]; to_->longs++; }
}
static __attribute__((noinline)) void put_plain(u32 *was, int at, u32 l) { u32 d[DEPTH]; int i; for (i = 0; i < DEPTH; i++) d[i] = -(l >> i & 1); put(was, at, d, l); }
/* a cell of pixels, four in a long */
static __attribute__((noinline)) void put_pixels(u32 *was, int at, const u32 *c)
{
	u32 d[8], to[8], h = 0; int i;
	for (i = 1; i < 8 && c[i] == c[0]; i++) ;
	if (i == 8 && c[0] == fours[aga_greys[c[0] & 255]]) { if (*was != (c[0] & 255)) put_plain(was, at, c[0] & 255); return; }
	for (i = 0; i < 8; i++) d[i] = u4((const u8 *)(c + i));
	c2p32(d);
	for (i = 0; i < 8; i++) to[c2p_plane[i]] = d[i];
	/* A product takes nothing down, so the upper half goes down between two of them. With one of them cells that differ in a few pixels of two planes, as edges do, had the same hash now and then */
	for (i = 0; i < DEPTH; i++) { h = (h ^ to[i]) * 0x9e3779b1; h = (h ^ h >> 16) * 0x85ebca6b; }
	h |= 0x80000000;                        /* tells it from a colour */
	TALLY(aga_mixed, 1);
	if (*was != h) put(was, at, to, h);
}
/* Rows of spans. The cells that lie in a span of one colour are done as they are; for the others there are bytes first */
static void part(int from, int to)
{
	static u32 room[AGA_W / 4 + 1]; u8 *const line = (u8 *)room; typedef u32 __attribute__((may_alias, aligned(1))) Four;
	const Span *s = span; u32 *was = to_->was + from * AGA_CELLS; int y, at = from * to_->pitch;
	for (y = from; y < to; y++, was += AGA_CELLS, at += to_->pitch) {
		const Span *const end = span + row[y + 1]; int x = 0, cell = 0, next = AGA_CELL;       /* next: where the cell ends */
#define FILL(stop) do { u8 *q = line + x, *const last = line + (stop); while (q < last) { *(Four *)q = four; q += 4; } } while (0)      /* up to three too many: the next ones come over them */
#define PIXELS() (put_pixels(was + cell, at + cell, room + cell * (AGA_CELL / 4)), cell++, next += AGA_CELL)
		while (s != end) {
			const Span p = *s++;
			if (p & 127 << 16) {
				const int n = p >> 16 & 127; const u32 step = p << 16; u32 grey = p & 0xff800000, k = grey >> 24; u8 *q = line + x, *const last = q + n;
				x += n; TALLY(aga_pixels, n);
				/* the next pixel's place in the table while this one is looked up: so nothing waits. It goes round: two pixels side by side can be black and white */
				do { const u32 this = k; grey += step; k = grey >> 24; *q++ = level[this]; } while (q != last);
				while (x >= next) PIXELS();
			} else {
				const u32 four = fours[p >> 24]; const int stop = x + (p & 0xffff);
				if (stop >= next) {
					if (x > next - AGA_CELL) { FILL(next); PIXELS(); }
					for (; stop >= next; cell++, next += AGA_CELL) if (was[cell] != (four & 255)) put_plain(was + cell, at + cell, four & 255);
					x = next - AGA_CELL;
				}
				FILL(stop); x = stop;
			}
		}
	}
}

int aga_open(const void *dat, u32 size, void *memory)
{
	int i, k;
	for (i = k = 0; i < 256; i++) { while (k < (1 << DEPTH) - 1 && aga_greys[k + 1] - i <= i - aga_greys[k]) k++; level[i] = k; fours[i] = k * 0x01010101u; }
	span = (Span *)((u8 *)memory + FILM_MEMORY);
	return film_open(dat, size, memory);
}
void aga_buffer(Buffer *b)
{
	int i, y, x;
	for (y = 0; y < H; y++) for (i = 0; i < DEPTH; i++) for (x = 0; x < AGA_CELLS; x++) b->plane[i][y * b->pitch + x] = 0;
	for (i = 0; i < AGA_CELLS * H; i++) b->was[i] = 0;
}
void aga_picture(int number, Buffer *b) { to_ = b; b->longs = 0; film_picture(number, BLACK, WHITE, span, row, part); }
