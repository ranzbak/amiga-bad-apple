/* The rows of src/film.c as pixels on the card, by the CPU: only what changed since the buffer's last picture. docs/cpu.md */
#include "cpu.h"

/* The card takes as long for one pixel as for two: so only pairs are written, and what is left out begins and ends with a pair */
typedef u32 __attribute__((may_alias)) Pair;
static struct { u32 left, right; } pixel[256];  /* of each grey, in the upper and in the lower half of a pair */
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define CARD(pair) (pair)
#else
#define CARD(pair) __builtin_bswap32(pair)      /* it is big endian */
#endif

/* A long piece of one grey that a buffer shows. Bits 31-26: that grey, its upper six bits, for the card shows no more; bits 25-13: where it begins; 12-0: where it ends */
typedef u32 Flat;
#define FLAT(grey, from, to) ((grey) & 0xfc000000 | (from) << 13 | (to))
#define FROM(f) ((int)((f) >> 13 & 0x1fff))
#define TO(f) ((int)((f) & 0x1fff))
enum { NONE = FLAT(0, W, W + 1) };              /* behind the last one of a row */
typedef Flat Kept[H][KEPT];

static Span *span; static u16 *row; static Kept *kept;
static u8 *at_; static int pitch_, buffer_;
#ifdef HOST
int cpu_writes;
#endif

int cpu_open(const void *dat, u32 size, void *memory)
{
	u32 i;
	kept = memory; span = (Span *)(kept + 3); row = (u16 *)(span + FEWSPANS);
	for (i = 0; i < 256; i++) { pixel[i].right = i >> 3 << 11 | i >> 2 << 5 | i >> 3; pixel[i].left = pixel[i].right << 16; }
	for (i = 0; i < 3; i++) cpu_forget(i, 0, H);
	return film_open(dat, size, (u8 *)(row + 512));
}
void cpu_forget(int buffer, int from, int to) { for (; from < to; from++) kept[buffer][from][0] = NONE; }

/* A row, up to last, on the card at to; was: what the card shows there now. A long piece of one grey is looked for among those; all else is quicker written than looked for.
   This, pixel[] and Flat are all that another program needs */
static void draw_row(Pair *const to, const Span *s, const Span *last, Flat *was)
{
	enum { LONG = 32, WORTH = 4 };          /* pixels: what is remembered, and what is worth leaving out */
	Flat new[KEPT], *add = new; const Flat *o = was;
	Pair *p = to; Span a; u32 g, step, l, both, left = 0; int n, k, x, end;
#define ONE(pair) do { *p++ = CARD(pair); WROTE(1); } while (0)
#define SPAN() (a = *s++, n = a & 127 << 16, step = a << 16, n && step)
even:	/* a pair begins at p */
	if (s == last) goto done;
	if (SPAN()) { n >>= 16; g = a & 0xffff0000; goto ramp; }
	n = n ? n >> 16 : (int)(a & 0xffff); l = pixel[a >> 24].left; both = l | pixel[a >> 24].right; x = 0;
	if (n < LONG) goto flat;
	goto look;
odd:	/* the pair at p has its first pixel: it waits in left */
	if (SPAN()) {
		g = a & 0xffff0000; n = (n >> 16) - 1;
		ONE(left | pixel[g >> 24].right); g += step;
ramp:		{
			u32 i = g >> 24;
			if ((k = n >> 1)) {             /* the next two are looked up before these two are written, for the 68080 waits for an address that is only just worked out */
				u32 h = g + step, j = h >> 24;
				for (;;) {
					const u32 pair = pixel[i].left, right = pixel[j].right;
					g = h + step; h = g + step; i = g >> 24; j = h >> 24;
					ONE(pair | right);
					if (!--k) break;
				}
			}
			if (n & 1) { left = pixel[i].left; goto odd; }
			goto even;
		}
	}
	n = n ? n >> 16 : (int)(a & 0xffff); l = pixel[a >> 24].left; both = l | pixel[a >> 24].right; x = 1;
	if (n < LONG) {
begun:		ONE(left | both & 0xffff); n--;
flat:		for (k = n >> 1; k; k--) ONE(both);
		if (n & 1) { left = l; goto odd; }
		goto even;
	}
look:	x += 2 * (p - to); end = x + n;
	if (add != new + KEPT - 1) *add++ = FLAT(a, x, end);
	while (TO(*o) <= x) o++;
	for (; FROM(*o) < end; o++) {
		const int o_end = TO(*o);
		if ((*o ^ a) >> 26 == 0) {
			const int from = (FROM(*o) > x ? FROM(*o) : x) + 1 & ~1, there = (o_end < end ? o_end : end) & ~1;
			if (there - from >= WORTH) {
				if (x & 1) { ONE(left | both & 0xffff); x++; }
				for (k = from - x >> 1; k; k--) ONE(both);
				p += there - from >> 1; x = there;
			}
		}
		if (o_end > end) break;
	}
	n = end - x;
	if (x & 1) goto begun;
	goto flat;
done:	*add = NONE;
	for (o = new; (*was++ = *o) != NONE; o++) ;
}
static void part(int from, int to)
{
	for (; from < to; from++) draw_row((Pair *)(at_ + from * pitch_), span + row[from], span + row[from + 1], kept[buffer_][from]);
}
void cpu_picture(float time, void *at, int pitch, int buffer)
{
	at_ = at; pitch_ = pitch; buffer_ = buffer;
	WROTE(-cpu_writes);
	film_picture(time < 0 ? 0 : (int)(time * FILM_RATE + .5f), BLACK, WHITE, span, row, part);
}
