/* The film's pictures out of the data file (docs/data.md), as rows of spans of grey. For whoever draws them: the 3D engine or the CPU */
#pragma once
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef short s16;
#define INLINE static inline __attribute__((always_inline))

#ifndef HALF                            /* src/film_half.c has all of this once more, 320x240 */
#define HALF 0
#endif
enum { W = 640 >> HALF, H = 480 >> HALF };

/* Pixels side by side whose grey changes evenly. Greys are 8.8 bits.
   Bits 31-23: the first pixel's grey, its upper nine bits. Bits 22-16: how many pixels, 1 to 127; bits 15-0: what each adds to the grey, signed.
   Or bits 22-16 are 0: all of one grey, and bits 15-0 are how many. The spans of a row are W pixels together */
typedef u32 Span;
INLINE int span_n(Span s) { const int n = s >> 16 & 127; return n ? n : (int)(s & 0xffff); }
INLINE int span_step(Span s) { return s >> 16 & 127 ? (s16)s : 0; }
INLINE int span_grey(Span s) { return s >> 16 & 0xff80; }

enum { FILM_RATE = 50,                  /* pictures a second in the file */
	FILM_MEMORY = 104 << 10,        /* bytes that film_open() wants, on a multiple of 16: any memory */
	FEWSPANS = 4096 };              /* as many as stay in the CPU's cache: more of them come in parts */
int film_open(const void *dat, u32 size, void *memory);    /* gives how many pictures there are; 0: this is not the file, or another version of it */
/* Works out picture number 0 to the last; they need not come in order. draw() gets it from top to bottom, some rows at a time, the last ones of all pictures in the last call: rows from to to - 1.
   Row y has span[row[y]] to span[row[y + 1] - 1], as long as draw() runs; the last call's stay. black, white: their greys, 8.8 bits. What a broken file has is wrong pictures, but always whole rows */
void film_picture(int number, int black, int white, Span span[FEWSPANS], u16 row[H + 1], void draw(int from, int to));

#ifdef HOST                             /* what a picture asks of the CPU: tools/costs.py makes clocks of it */
enum { C_CORNERS, C_LINES, C_RAMPS, C_MOVES, C_SPANS, COUNTS };
extern int film_counts[COUNTS];
#define COUNT(what, n) (film_counts[what] += (n))
#else
#define COUNT(what, n) ((void)0)
#endif
