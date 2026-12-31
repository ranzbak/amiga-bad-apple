/* A picture: outlines out of the file, their straight pieces as ramps of grey row by row, and those as spans. docs/data.md, docs/engine.md */
#include "film.h"
#include "format.h"

enum { LUNIT = 1 + HALF, UNIT = 1 << LUNIT,     /* the file's steps in a pixel */
	LOOK2 = 8,                              /* the longest code of the small tables */
	MOSTLINES = 8192, MOSTACTIVE = 512 };

/* Rows of a straight piece of an outline. In each the grey rises by v over w pixels from x on, and x goes on by dx a row */
typedef struct { int x, dx; int w, s; s16 v, rows; u16 next; } Line;     /* x, dx: 16.16; w: 24.8; s: what a pixel adds, 8.8; v: 1/UNIT steps of grey; next: the next one that begins in the same row */
typedef struct { u8 length, across, down, turns; } Corner;              /* across, down: classes; turns: bit 0, 1: the other way than before; or 4: end, 5: close */
typedef struct { u8 length, value; } Code;
typedef struct { Corner corner[1 << LOOK]; Code start[1 << LOOK2], step[1 << LOOK2], soft[1 << LOOK2]; Line line[MOSTLINES]; } Memory;
_Static_assert(sizeof(Memory) <= FILM_MEMORY, "FILM_MEMORY");

static const u8 *film; static u32 film_size; static int film_pictures;
static Memory *mem;
static u16 first_line[H]; static int nlines;
#ifdef HOST
int film_counts[COUNTS];
#endif

/* the file is big endian, and a 68k reads a long anywhere */
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
typedef u32 __attribute__((may_alias, aligned(1))) Any;
INLINE u32 u4(const u8 *p) { return *(const Any *)p; }
#else
INLINE u32 u4(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
#endif
/* 25 bits or more from this one on, at the top */
INLINE u32 bits(u32 at) { return u4(film + (at >> 3)) << (at & 7); }

/* ------------------------------------------------------------------ the file */
/* Codes of these lengths, the shorter ones first, and in each length in their order. to() writes n of the table from i on. 0: they do not fit */
static int make_codes(const u8 *length, int n, int look, void to(int i, int n, int length, int value))
{
	int l, k, at = 0;
	for (l = 1; l <= look; l++) for (k = 0; k < n; k++) if (length[k] == l) {
		if (at + (1 << look - l) > 1 << look) return 0;
		to(at, 1 << look - l, l, k); at += 1 << look - l;
	}
	return 1;
}
static void to_corner(int i, int n, int length, int k)
{
	Corner c; c.length = length;
	if (k >= C_END) { c.across = c.down = 0; c.turns = 4 + k - C_END; }
	else { c.across = k % BIG; c.down = k / BIG % BIG; c.turns = k / (BIG * BIG); }
	while (n--) mem->corner[i++] = c;
}
static Code *codes;
static void to_code(int i, int n, int length, int k) { while (n--) { codes[i].length = length; codes[i++].value = k; } }

int film_open(const void *dat, u32 size, void *memory)
{
	const u8 *const length = (const u8 *)dat + HEAD; u32 i;
	film = dat; film_size = size; mem = memory;
	if (size < HEAD + LENGTHS + 8 || u4(film) != MAGIC || (film_pictures = u4(film + 4)) <= 0 || film_pictures > 1 << 20) return 0;
	if (u4(film + 8) > size || size - u4(film + 8) < 4 * (u32)film_pictures) return 0;
	for (i = 0; i < sizeof(Corner) << LOOK; i++) ((u8 *)mem->corner)[i] = 0;        /* what is no code has the length 0: it ends a picture */
	for (i = 0; i < 3 * sizeof(Code) << LOOK2; i++) ((u8 *)mem->start)[i] = 0;
	if (!make_codes(length, CORNERS, LOOK, to_corner)) return 0;
	codes = mem->start; if (!make_codes(length + CORNERS, STARTS, LOOK2, to_code)) return 0;
	codes = mem->step; if (!make_codes(length + CORNERS + STARTS, STEPS, LOOK2, to_code)) return 0;
	codes = mem->soft; if (!make_codes(length + CORNERS + STARTS + STEPS, SOFTS, LOOK2, to_code)) return 0;
	return film_pictures;
}

/* ------------------------------------------------------------------ outlines */
static int grey_of_unit;                        /* of 1/UNIT step, 8.8 */
/* some rows from row on, in each of which the outline goes on by dx, and up or down by h units: its middle there is at x */
INLINE void add_line(int row, int rows, int x, int dx, int wide, int h, int step, int soft)
{
	Line *const l = mem->line + nlines; const int w = (wide >> 8) + soft, v = step * h;
	if (nlines == MOSTLINES) return;
	l->x = x - (w << 7); l->dx = dx; l->w = w; l->v = v; l->rows = rows;
	l->s = v * grey_of_unit * 256 / w;
	l->next = first_line[row]; first_line[row] = ++nlines;
}
/* a straight piece; all in units, ya < yb */
INLINE void add_piece(int xa, int ya, int xb, int yb, int step, int soft)
{
	const int slope = (xb - xa) * (1 << 16) / (yb - ya), across = slope < 0 ? -slope : slope, end = yb >> LUNIT, top = ya & UNIT - 1, bottom = yb & UNIT - 1;
	int row = ya >> LUNIT, x = xa << 16 - LUNIT;
	COUNT(C_CORNERS, 1);
	if (row == end) { const int h = yb - ya; add_line(row, 1, xa + xb << 15 - LUNIT, 0, across * h >> LUNIT, h, step, soft); return; }
	if (top) {
		const int h = UNIT - top;
		add_line(row++, 1, x + (slope * h >> LUNIT + 1), 0, across * h >> LUNIT, h, step, soft); x += slope * h >> LUNIT;
	}
	if (row < end) { add_line(row, end - row, x + (slope >> 1), slope, across, UNIT, step, soft); x += slope * (end - row); }
	if (bottom) add_line(end, 1, x + (slope * bottom >> LUNIT + 1), 0, across * bottom >> LUNIT, bottom, step, soft);
}
INLINE int number(u32 b, int class) { return (int)((b >> 1 | 0x80000000) >> 1 >> 31 - class); }   /* its upper one is not in the file */
/* gives the grey at the left edge of all rows, in steps */
static int read_outlines(u32 number_)
{
	const u32 end = film_size * 8 - 64;
	u32 at = u4(film + u4(film + 8) + 4 * number_); int x = 0, y = 0, down_to = 0, left, right_to_left = 0, down_to_up = 0;
	if (at >= film_size - 8) return 0;
	at *= 8; left = bits(at) >> 27; at += 5;
	for (;;) {
		u32 b = bits(at); const Code start = mem->start[b >> 32 - LOOK2]; Code c; int step, soft, x0, y0;
		if (!start.length || start.value == S_LAST) break;
		at += start.length; b <<= start.length;
		if (start.value != S_ON) {
			const int k = start.value;
			down_to += number(b, k); if (k) at += k - 1;
			x = (int)(bits(at) >> 21) - LEFT; y = down_to; at += 11;
			if (x > WIDE - LEFT || y > 960) break;
		}
		b = bits(at);
		c = mem->step[b >> 32 - LOOK2]; b <<= c.length; at += c.length; step = c.value;
		c = mem->soft[b >> 32 - LOOK2]; at += c.length; soft = softs[c.value] >> HALF;
		x0 = x; y0 = y;
		for (;;) {
			const Corner k = mem->corner[(b = bits(at)) >> 32 - LOOK]; int xb, yb;
			at += k.length;
			if (k.turns >= 4 || !k.length || at > end) {
				if (k.turns != 5) break;
				xb = x0; yb = y0;
			} else {
				right_to_left ^= -(k.turns & 1); down_to_up ^= -(k.turns >> 1);
				b = bits(at);
				xb = x + (number(b, k.across) ^ right_to_left) - right_to_left; if (k.across) { b <<= k.across - 1; at += k.across - 1; }
				yb = y + (number(b, k.down) ^ down_to_up) - down_to_up; if (k.down) at += k.down - 1;
				if ((u32)(xb + LEFT) > WIDE || (u32)yb > 960) return left;
			}
			if (yb > y) add_piece(x, y, xb, yb, step, soft);
			else if (yb < y) add_piece(xb, yb, x, y, -step, soft);
			x = xb; y = yb;
			if (k.turns >= 4) break;
		}
		if (at > end) break;
	}
	return left;
}

/* ------------------------------------------------------------------ rows */
enum { SAME = 3 << 8 };                         /* greys that are as good as the same */
void film_picture(int number_, int black, int white, Span span[MOSTSPANS], u16 row[H + 1])
{
	const Line *active[MOSTACTIVE]; struct { int x, s, v; } end[MOSTACTIVE];
	Span *s = span; Span *const last = span + MOSTSPANS - W;
	int y, nactive = 0, left;
	for (y = 0; y < H; y++) first_line[y] = 0;
	nlines = 0; grey_of_unit = (white - black) / (31 * UNIT);
	left = number_ < 0 || number_ >= film_pictures ? 0 : read_outlines(number_) * UNIT;
	COUNT(C_LINES, nlines);
	for (y = 0; y < H; y++) {
		int i, kept = 0, nend = 0;
		int p = 0, n = 0, was = 0, change = 0;          /* the next pixel; the span that is not written yet */
		int x = 0, v = left, grey = black + left * grey_of_unit, slope = 0;       /* x: 24.8, how far the row is worked out; the grey there */
		row[y] = s - span;
		if (s > last) { *s++ = (u32)black << 16 & 0xff800000 | W; continue; }
#define PUT() (*s++ = change && n < 128 ? (u32)was << 16 & 0xff800000 | n << 16 | change & 0xffff : (u32)was << 16 & 0xff800000 | n)
#define GO(to) do { \
			const int to_ = (to); int k = (to_ + 127 >> 8) - p; \
			if (k > 0) { \
				int a = grey + (slope * ((p << 8) + 128 - x) >> 8), step = slope; \
				if (k > W - p) k = W - p; \
				if (n && !change && !step && a - was < SAME && was - a < SAME) n += k; \
				else if (n == 1 && k == 1) { change = a - was; n = 2; }        /* any two pixels are even */ \
				else if (k) { \
					if (n) PUT(); \
					for (; k > 127 && step; k -= 127, a += 127 * step, p += 127) { was = a; n = 127; change = step; PUT(); } \
					was = a; n = k; change = k > 1 ? step : 0; \
				} \
				p += k; \
			} \
			grey += slope * (to_ - x) >> 8; x = to_; \
		} while (0)
#define END_FIRST() do { \
			GO(end[0].x); slope -= end[0].s; v += end[0].v; \
			for (nend--, i_ = 0; i_ < nend; i_++) end[i_] = end[i_ + 1]; \
			if (!nend) { slope = 0; grey = black + v * grey_of_unit; } \
		} while (0)
		for (i = first_line[y]; i; ) {
			const Line *const l = mem->line + i - 1; int k = nactive;
			i = l->next;
			if (nactive == MOSTACTIVE) continue;
			for (nactive++; k && active[k - 1]->x > l->x; k--) active[k] = active[k - 1];
			active[k] = l; COUNT(C_MOVES, nactive - 1 - k);
		}
		COUNT(C_RAMPS, nactive);
		for (i = 0; i < nactive; i++) {
			Line *const l = (Line *)active[i]; const int from = l->x >> 8, to = from + l->w; int i_, k;
			while (nend && end[0].x <= from) END_FIRST();
			GO(from);
			slope += l->s;
			for (k = nend++; k && end[k - 1].x > to; k--) end[k] = end[k - 1];
			end[k].x = to; end[k].s = l->s; end[k].v = l->v;
			if (--l->rows) {
				const int at = l->x += l->dx;
				for (k = kept++; k && active[k - 1]->x > at; k--) active[k] = active[k - 1];
				active[k] = l; COUNT(C_MOVES, kept - 1 - k);
			}
		}
		nactive = kept;
		{ int i_; while (nend) END_FIRST(); }
		GO(W << 8);
		PUT();
	}
	row[H] = s - span; COUNT(C_SPANS, s - span);
}
