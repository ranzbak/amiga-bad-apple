/* The data file, as the player reads it and tools/pack.c writes it: docs/data.md */
#pragma once
enum { MAGIC = 0x42414431, LOOK = 11,           /* "BAD1"; the longest code */
	BIG = 12,                               /* classes of numbers: 0, 1, 2-3, 4-7 ... up to 2047, without the sign */
	CORNERS = 4 * BIG * BIG + 2, C_END = CORNERS - 2, C_CLOSE,      /* a corner: across + BIG * (down + BIG * signs); or the outline ends, or goes back to its start */
	STARTS = BIG + 2, S_ON = BIG, S_LAST,   /* an outline begins so far under the one before; at the end of the one before; or there is none */
	STEPS = 32, SOFTS = 8,
	LENGTHS = CORNERS + STARTS + STEPS + SOFTS,
	LEFT = 8, WIDE = 1296,                  /* x + LEFT is 0 to WIDE, in half pixels, 11 bits; y 0 to 960 */
	HEAD = 16 };                            /* magic, pictures, where their places are, 0; then the codes' lengths, a byte each */
/* how much wider an outline's edge is than its slope makes it, in 1/256 pixels */
static const unsigned short softs[SOFTS] = { 384, 576, 896, 1536, 2560, 4352, 7680, 14080 };
