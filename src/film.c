/* A picture: outlines out of the file, their straight pieces as ramps of grey row by row, and those as spans. docs/data.md, docs/engine.md */
#include "film.h"
#include "format.h"

enum { LUNIT = 1 + HALF, UNIT = 1 << LUNIT,     /* the file's steps in a pixel */
	LOOK2 = 8,                              /* the longest code of the small tables */
	MOSTPOINTS = 8192, MOSTLINES = 1024, MOSTACTIVE = 512 };

/* The outlines as they come from the file: from each point to the one after it goes a straight piece, but where step is 0. next: the next one whose piece begins in the same row, 0: none.
   All of them have to stay in the CPU's cache, for the rows take them in another order: so their rows are worked out when they begin */
typedef struct { s16 x, y; u16 next; u8 step, soft; } Point;

/* Rows of a straight piece of an outline. In each the grey rises by v over w pixels from x on, and x goes on by dx a row */
typedef struct { int x, dx, w, s, v; u16 rows, next; } Line;      /* x, dx: 16.16; w: 24.8; s: what a pixel adds; v, s: greys of 8.8; next: the next one that begins in the same row, or that is free */
typedef struct { u8 length, across, down, turns; } Corner;              /* across, down: classes; turns: bit 0, 1: the other way than before; or 4: end, 5: close */
typedef struct { u8 length, value; } Code;
typedef struct { Corner corner[1 << LOOK]; Code start[1 << LOOK2], step[1 << LOOK2], soft[1 << LOOK2]; Point point[MOSTPOINTS + 1]; Line line[MOSTLINES]; } Memory;
_Static_assert(sizeof(Memory) <= FILM_MEMORY, "FILM_MEMORY");

static const u8 *film; static u32 film_size; static int film_pictures;
static Memory *mem;
static u16 first_point[H + 1], first_line[H + 1]; static int npoints, nlines, free_line;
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
	const int w = (wide >> 8) + soft, v = step * h * grey_of_unit, i = free_line ? free_line : nlines < MOSTLINES ? ++nlines : 0; Line *const l = mem->line + i - 1;
	if (!i) return;
	if (free_line) free_line = l->next;
	COUNT(C_LINES, 1);
	l->x = x - (w << 7); l->dx = dx; l->w = w; l->v = v; l->rows = rows;
	l->s = v * 256 / w;
	l->next = first_line[row]; first_line[row] = i;
}
/* a straight piece; all in units, ya < yb */
INLINE void add_piece(int xa, int ya, int xb, int yb, int step, int soft)
{
	const int slope = (xb - xa) * (1 << 16) / (yb - ya), across = slope < 0 ? -slope : slope, end = yb >> LUNIT, top = ya & UNIT - 1, bottom = yb & UNIT - 1;
	int row = ya >> LUNIT, x = xa << 16 - LUNIT;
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
	u32 at = u4(film + u4(film + 8) + 4 * number_); int x = 0, y = 0, down_to = 0, left, right_to_left = 0, down_to_up = 0; Point *p;
	if (at >= film_size - 8) return 0;
	p = mem->point + 1; npoints = 1;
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
		c = mem->soft[b >> 32 - LOOK2]; at += c.length; soft = c.value;
		x0 = x; y0 = y;
#define POINT() do { p->x = x; p->y = y; p->step = 0; if (npoints == MOSTPOINTS) return left; } while (0)
		POINT();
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
			if (yb != y) { const int row = (yb < y ? yb : y) >> LUNIT; p->step = step; p->soft = soft; p->next = first_point[row]; first_point[row] = npoints; COUNT(C_CORNERS, 1); }
			p++; npoints++; x = xb; y = yb;
			POINT();
			if (k.turns >= 4) break;
		}
		p++; npoints++;
		if (at > end) break;
	}
	return left;
}

/* ------------------------------------------------------------------ rows */
/* From pixel x on the grey is more, and each pixel adds s more than before. A ramp is two of these, so it does not matter how ramps lie over each other */
typedef struct { int x, more, s; } Event;
/* n pixels from this grey on */
#define PUT(n_) do { \
		int k = (n_), g = grey; const int next = g + (step ? k * step : 0), last = next - step; \
		if (__builtin_expect((u32)(g | last - 128 | last + 127) >> 16, 0)) s = put_cut(s, k, g, last), single = 0;      /* ramps over each other may leave the greys that there are: tools/vector.c counts on this. 128: the span has the grey but for up to that */ \
		else if (k == 1) {                      /* any two pixels are even */ \
			if (single) { s[-1] = s[-1] & 0xff800000 | 2 << 16 | g - single & 0xffff; single = 0; } \
			else { *s++ = (u32)g << 16 & 0xff800000 | 1; single = g; } \
		} else { \
			single = 0; \
			if (step) { \
				for (; k > 127; k -= 127) { *s++ = (u32)g << 16 & 0xff800000 | 127 << 16 | step & 0xffff; g += 127 * step; } \
				k = k << 16 | step & 0xffff; \
			} \
			*s++ = (u32)g << 16 & 0xff800000 | k; \
		} \
		grey = next; \
	} while (0)
static __attribute__((noinline)) Span *put_cut(Span *s, int n, int grey, int last)
{
	int step;
	grey = grey < 128 ? 128 : grey > 0xff80 ? 0xff80 : grey; last = last < 128 ? 128 : last > 0xff80 ? 0xff80 : last;
	step = n > 1 ? (last - grey) / (n - 1) : 0;
	for (; n > 127; n -= 127, grey += 127 * step) *s++ = (u32)grey << 16 & 0xff800000 | (step ? 127 << 16 | step & 0xffff : 127);
	*s++ = (u32)grey << 16 & 0xff800000 | (step ? n << 16 | step & 0xffff : n);
	return s;
}
/* puts it where it belongs, from left to right; most often that is the end */
#define ADD_EVENT(x_, more_, s_) do { \
		const int at = (x_); Event *k = ++last; \
		for (; __builtin_expect(k[-1].x > at, 0); k--) { *k = k[-1]; COUNT(C_MOVES, 1); } \
		k->x = at; k->more = (more_); k->s = (s_); \
	} while (0)
void film_picture(int number_, int black, int white, Span span[FEWSPANS], u16 row[H + 1], void draw(int from, int to))
{
	static Line *orders[2][MOSTACTIVE + 2], *fresh[MOSTACTIVE + 2]; static Event events[2 * MOSTACTIVE + 2];     /* orders: from left to right, for this row and for the next one, by turns */
	static Line before = { -0x7fffffff, 0, 0, 0, 0, 0, 0 }, after = { 0x7fffffff, 0, 0, 0, 0, 0, 0 };
	Span *s = span; const Span *const full = span + FEWSPANS - W;
	int y, left, nactive = 0, from = 0;
	for (y = 0; y <= H; y++) first_line[y] = first_point[y] = 0;
	nlines = free_line = 0; grey_of_unit = (white - black) / (31 * UNIT);
	left = number_ < 0 || number_ >= film_pictures ? 0 : read_outlines(number_) * UNIT;
	left = black + left * grey_of_unit;
	orders[0][0] = orders[1][0] = fresh[0] = &before; orders[0][1] = &after; events[0].x = -1;
	for (y = 0; y < H; y++) {
		Line **new = fresh + 1, **end_new = new, **a = orders[y & 1] + 1, **kept = orders[~y & 1] + 1, *next_old, *next_new;
		Event *last = events; int i;
		if (s > full) { row[y] = s - span; COUNT(C_SPANS, s - span); draw(from, y); from = y; s = span; }
		row[y] = s - span;
		for (i = first_point[y]; i; ) {
			const Point *const a = mem->point + i, *const b = a + 1; const int soft = softs[a->soft] >> HALF;
			i = a->next;
			if (a->y < b->y) add_piece(a->x, a->y, b->x, b->y, a->step, soft); else add_piece(b->x, b->y, a->x, a->y, -a->step, soft);
		}
		for (i = first_line[y]; i; ) {
			Line *const l = mem->line + i - 1, **k = end_new;
			i = l->next;
			if (nactive == MOSTACTIVE) continue;
			for (nactive++, end_new++; k[-1]->x > l->x; k--) { *k = k[-1]; COUNT(C_MOVES, 1); }
			*k = l;
		}
		*end_new = &after;
		COUNT(C_RAMPS, nactive);
		/* two loops: one would have more in hand than a 68k has registers */
		next_old = *a++; next_new = *new++;
		{
			int right = before.x, new_x = next_new->x;
			for (i = nactive; i--; ) {
				Line *l = next_old; int x = l->x, first, end, begin;
				if (__builtin_expect(x <= new_x, 1)) next_old = *a++; else { l = next_new; x = new_x; next_new = *new++; new_x = next_new->x; }
				begin = x >> 8; end = begin + l->w + 127 >> 8; first = begin + 127 >> 8;
				if (first < W) {
					if (first < 0) first = 0;
					if (end > first) {
						const int step = l->s, more = step * ((first << 8) + 128 - begin) >> 8;
						ADD_EVENT(first, more, step);
						if (end < W) ADD_EVENT(end, l->v - more - step * (end - first), -step);
					} else ADD_EVENT(first, l->v, 0);
				}
				if (--l->rows) {
					l->x = x += l->dx;
					if (__builtin_expect(x >= right, 1)) { *kept++ = l; right = x; }
					else { Line **k = kept++; for (; k[-1]->x > x; k--) { *k = k[-1]; COUNT(C_MOVES, 1); } *k = l; }
				} else { nactive--; l->next = free_line; free_line = l - mem->line + 1; }
			}
			*kept = &after;
		}
		last[1].x = W;
		{
			const Event *e = events + 1; int at = 0, grey = left, step = 0, single = 0;
			for (; ; e++) {
				const int n = e->x - at;
				if (n) { at += n; PUT(n); }
				if (at == W) break;
				grey += e->more; step += e->s;
			}
		}
	}
	row[H] = s - span; COUNT(C_SPANS, s - span);
	draw(from, H);
}
