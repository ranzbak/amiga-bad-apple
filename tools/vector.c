/* vector film.gray first count step > outlines : pictures of 640x480 bytes of grey, 60 a second, as outlines between areas of one grey, docs/data.md. -DLOOK_AT: also the pictures, film and ours side by side, into look.gray. first, step: in the pictures of the data file, 50 a second; each is the nearest one of the film.
   What a corner may cost: BITS squared greys for each bit that it takes in the file. And a picture that would take the Amiga too long is made again with more BITS */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/film.h"
#include "../src/format.h"

enum { GLOW = 99 * FILM_RATE, GLOW_END = 111 * FILM_RATE };     /* the moon: its glow stands there for seconds, so that its steps would be seen */
/* Millions of the Amiga's clocks for a picture, estimated, tools/costs.py has better ones: a picture ought to stay below SMOOTH, 1/50 s, if up to WORTH times the BITS do it; and has to stay below MOST, 1/25 s. Both with some room */
static const float SMOOTH = 2.2f, MOST = 4.2f, WORTH = 3;
enum { N = W * H, MOSTPOINTS = 4 * N, MOSTCORNERS = 65536, MOSTCHAINS = 16384 };
static float BITS;
enum { SPARK = 5 };                     /* so much more counts a spark that is alone in the dark: the eye finds it at once */
#define CORNER (12 * BITS)              /* about what a corner takes, an outline without its corners, and a pixel more of outline */
#define OUTLINE (24 * BITS)
#define LENGTH (1.2f * BITS)

static u8 film[N], sharp[N];
/* The eye sees small steps in the dark, where nothing bright is near: so they count for more. */
static float heavy[N];                  /* for a squared error at a pixel */
static float in_the_dark(float brightest) { return brightest < 64 ? 20 - brightest * (19 / 64.f) : 1; }
static void weigh(void)
{
	enum { FAR = 6 }; static u8 most[N]; int x, y, k;
	for (y = 0; y < H; y++) for (x = 0; x < W; x++) { int m = 0; for (k = x < FAR ? -x : -FAR; k <= FAR && x + k < W; k++) if (film[y * W + x + k] > m) m = film[y * W + x + k]; most[y * W + x] = m; }
	for (y = 0; y < H; y++) for (x = 0; x < W; x++) { int m = 0; for (k = y < FAR ? -y : -FAR; k <= FAR && y + k < H; k++) if (most[(y + k) * W + x] > m) m = most[(y + k) * W + x]; heavy[y * W + x] = in_the_dark(m); }
}
static int area[N]; static double sum[N], size[N];

/* ------------------------------------------------------------------ areas */
/* An edge between two greys is some pixels wide: these get the grey of the side that they are nearer to. What rises evenly over more than about 4 pixels stays as it is */
static void sharpen(void)
{
	static u8 was[N]; int round, x, y, i, j;
	memcpy(sharp, film, N);
	for (round = 0; round < 2; round++) {
		memcpy(was, sharp, N);
		for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
			const u8 *const p = was + y * W + x; const int v = *p; int low = 255, high = 0, lowest = 255, highest = 0;
			if (abs(v - p[x ? -1 : 0]) + abs(v - p[x < W - 1]) + abs(v - p[y ? -W : 0]) + abs(v - p[y < H - 1 ? W : 0]) < 12) continue;
			for (j = -3; j <= 3; j++) if (y + j >= 0 && y + j < H) for (i = -3; i <= 3; i++) if (x + i >= 0 && x + i < W) {
				const int q = p[j * W + i];
				if (q < lowest) lowest = q;
				if (q > highest) highest = q;
				if (abs(i) <= 1 && abs(j) <= 1) { if (q < low) low = q; if (q > high) high = q; }
			}
			if ((high - low) * 2 >= highest - lowest) sharp[y * W + x] = high - v < v - low ? high : low;
		}
	}
}

typedef struct { int a, b, length; } Border;
static int by_areas(const void *p, const void *q) { const Border *a = p, *b = q; return a->a != b->a ? a->a - b->a : a->b - b->b; }
static int find(int a) { while (area[a] != a) a = area[a] = area[area[a]]; return a; }
static Border border(int a, int b) { return (Border){ a < b ? a : b, a < b ? b : a, 1 }; }
/* Puts together areas as long as that costs less error than their border costs bits, the cheapest first */
static void make_areas(void)
{
	static Border list[2 * N]; static int with[N], beside[N]; static float cost[N]; int i, k, n = 0; float limit;
#define ALIKE(i, j) (sharp[i] + 4 >> 3 == sharp[j] + 4 >> 3)
	for (i = 0; i < N; i++) area[i] = i, sum[i] = size[i] = 0;
	for (i = 0; i < N; i++) { if (i % W && ALIKE(i, i - 1)) area[find(i)] = find(i - 1); if (i >= W && ALIKE(i, i - W)) area[find(i)] = find(i - W); }
	for (i = 0; i < N; i++) { const int a = find(i); sum[a] += sharp[i]; size[a]++; }
	for (i = 0; i < N; i++) {
		if (i % W && find(i) != find(i - 1)) list[n++] = border(find(i), find(i - 1));
		if (i >= W && find(i) != find(i - W)) list[n++] = border(find(i), find(i - W));
	}
	for (limit = 1 / 64.f; ; ) {
		int m = 0, merged = 0;
		qsort(list, n, sizeof *list, by_areas);
		for (i = 0; i < n; i++) if (m && list[m - 1].a == list[i].a && list[m - 1].b == list[i].b) list[m - 1].length += list[i].length; else list[m++] = list[i];
		n = m;
		for (i = 0; i < n; i++) cost[list[i].a] = cost[list[i].b] = 1e30f, beside[list[i].a] = beside[list[i].b] = 0;
		for (i = 0; i < n; i++) beside[list[i].a]++, beside[list[i].b]++;
		for (i = 0; i < n; i++) {
			const int a = list[i].a, b = list[i].b; const double d = sum[a] / size[a] - sum[b] / size[b];
			float c = d * d * size[a] * size[b] / (size[a] + size[b]) / (list[i].length * LENGTH + OUTLINE);
			for (k = 0; k < 2; k++) { const int s = k ? b : a, on = k ? a : b; if (size[s] < 60 && beside[s] == 1 && size[on] > 2000 && sum[on] < 32 * size[on] && fabs(d) > 24) c *= SPARK; }
			if (c < cost[a]) cost[a] = c, with[a] = b;
			if (c < cost[b]) cost[b] = c, with[b] = a;
		}
		for (i = 0; i < n; i++) for (k = 0; k < 2; k++) {
			const int a = k ? list[i].b : list[i].a, b = with[a];
			if (cost[a] > limit || with[b] != a || area[a] != a || area[b] != b) continue;
			area[a] = b; sum[b] += sum[a]; size[b] += size[a]; merged++;
		}
		for (m = i = 0; i < n; i++) { const int a = find(list[i].a), b = find(list[i].b), l = list[i].length; if (a != b) { list[m] = border(a, b); list[m++].length = l; } }
		n = m;
		if (!merged) { if (limit >= 1) break; limit *= 2; }
	}
	for (i = 0; i < N; i++) area[i] = find(i);
}

/* ------------------------------------------------------------------ what outlines draw */
typedef struct { short x, y; } Corner;  /* in half pixels */
typedef struct { int n, closed, first, a, b, soft; } Chain;      /* corners: at[first] on; the areas on its left and right hand */
static Corner corner[MOSTCORNERS]; static int ncorners;
static int at[4 * MOSTCORNERS], nat;    /* corner numbers */
static Chain chain[MOSTCHAINS]; static int nchains;
static int level[N];                    /* of an area, 0 to 31 */
static float drawn[N];                  /* what is there so far, 0 to 255, but the player cuts off what is less or more */
static float square_off(float now, float film) { const float d = film - (now < 0 ? 0 : now > 255 ? 255 : now); return d * d; }
enum { OUTSIDE = -2, BASE = -1 };
static int base;
static int level_of(int a) { return a == BASE ? base : level[a]; }

static float change[H][W + 1], from_here[H][W + 1]; static int low[H], high[H], top, bottom;      /* a change of the picture that is tried */
static void begin(void) { top = H; bottom = -1; }
static void one_row(int y, float x, float wide, float v)        /* a ramp of v over wide pixels with x in its middle */
{
	const float from = x - wide / 2, by = v / wide; int i = (int)floorf(from + .5f), end = (int)ceilf(from + wide - .5f);
	if (i < 0) i = 0;
	if (end < 0) end = 0;
	if (end > W) end = W;
	if (y < top) { int k; for (k = y; k < (bottom < 0 ? y + 1 : top); k++) low[k] = W, high[k] = 0; top = y; if (bottom < 0) bottom = y; }
	while (bottom < y) { bottom++; low[bottom] = W; high[bottom] = 0; }
	if (i < low[y]) low[y] = i < W ? i : W;
	if (end > high[y]) high[y] = end;
	for (; i < end; i++) { const float k = (i + .5f - from) * by; change[y][i] += k; }
	from_here[y][end] += v;
}
/* the same as add_piece() of src/film.c. grey: 0 to 255 */
static void draw(Corner p, Corner q, float grey, int soft)
{
	const float wider = softs[soft] / 256.f; int ya = p.y, yb = q.y, xa = p.x, xb = q.x, y; float slope;
	if (ya == yb || !grey) return;
	if (ya > yb) { const int x = xa, y = ya; xa = xb; ya = yb; xb = x; yb = y; grey = -grey; }
	slope = (float)(xb - xa) / (yb - ya);
	for (y = ya; y < yb; ) {
		const int row = y >> 1, next = 2 * row + 2 < yb ? 2 * row + 2 : yb, h = next - y;
		one_row(row, (xa + slope * (y + h * .5f - ya)) * .5f, fabsf(slope) * h * .5f + wider, grey * h * .5f);
		y = next;
	}
}
/* gives how much less the squared error is with the change, and keeps or drops it */
static float end_(int keep)
{
	float less = 0; int y, x;
	for (y = top; y <= bottom; y++) {
		float v = 0, by[W]; const int from = low[y]; int to = high[y]; float *const now = drawn + y * W; const u8 *const f = film + y * W; const float *const often = heavy + y * W;
		for (x = from; x < to; x++) { v += from_here[y][x]; by[x] = v + change[y][x]; from_here[y][x] = change[y][x] = 0; }
		v += from_here[y][to]; from_here[y][to] = 0;
		if (fabsf(v) > .01f) for (; to < W; to++) by[to] = v;
		for (x = from; x < to; x++) less += (square_off(now[x], f[x]) - square_off(now[x] + by[x], f[x])) * often[x];
		if (keep) for (x = from; x < to; x++) now[x] += by[x];
	}
	begin();
	return less;
}
/* a level is 255 / 31 greys */
static float grey_of(const Chain *c) { return (level_of(c->a) - level_of(c->b)) * (255 / 31.f); }
static void draw_chain(const Chain *c, float grey, int soft) { const int *const k = at + c->first; int i; for (i = 0; i + 1 < c->n; i++) draw(corner[k[i]], corner[k[i + 1]], grey, soft); }

/* ------------------------------------------------------------------ outlines */
/* between pixels; at a corner of pixels x, y, 0 to W, 0 to H, one goes on to the right, down, left, up */
static u8 walked[2][(W + 1) * (H + 1)];
static const int DX[] = { 1, 0, -1, 0 }, DY[] = { 0, 1, 0, -1 };
static int area_at(int x, int y) { return x >= W || y < 0 || y >= H ? OUTSIDE : x < 0 ? BASE : area[y * W + x]; }
static int edge(int x, int y, int d, int *a, int *b)
{
	static const int ax[] = { 0, 0, -1, -1 }, ay[] = { -1, 0, 0, -1 }, bx[] = { 0, -1, -1, 0 }, by[] = { 0, 0, -1, -1 };
	*a = area_at(x + ax[d], y + ay[d]); *b = area_at(x + bx[d], y + by[d]);
	return *a != OUTSIDE && *b != OUTSIDE && *a != *b;
}
static int edges(int x, int y) { int d, a, b, n = 0; for (d = 0; d < 4; d++) n += edge(x, y, d, &a, &b); return n; }
static u8 *mark(int x, int y, int d) { return &walked[d & 1][(y - (d == 3)) * (W + 1) + x - (d == 2)]; }

typedef struct { float x, y; } Point;
/* where the film is half way between the greys of both sides, near this bit of an edge */
static Point where(int x, int y, int d, float half)
{
	const int down = !(d & 1), px = x - (d == 2) - (d & 1), py = y - (d == 3) - down, by = down ? W : 1; int k; float t = .5f; Point r;
	if (px < 0) return (Point){ -2, py + .5f };
	{
		const u8 *const p = film + py * W + px; const int most = down ? H - 1 - py : W - 1 - px, least = down ? -py : -px;
		static const int order[] = { 0, -1, 1, -2, 2 };
		for (k = 0; k < 5; k++) {
			const int i = order[k];
			if (i < least || i + 1 > most) continue;
			if (p[i * by] < half != p[(i + 1) * by] < half) { t = i + (half - p[i * by]) / (p[(i + 1) * by] - p[i * by]); break; }
		}
		if (t < -.6f) t = -.6f;
		if (t > 1.6f) t = 1.6f;
	}
	r.x = px + .5f + (down ? 0 : t); r.y = py + .5f + (down ? t : 0);
	return r;
}
static int corner_of[(W + 1) * (H + 1)];
static int new_corner(Point p) { const Corner c = { lrintf(2 * p.x), lrintf(2 * p.y) }; if (ncorners == MOSTCORNERS) exit(3); corner[ncorners] = c; return ncorners++; }
/* fewer points: the least squared error, an even move of an edge by one pixel counts as much as the step of its greys, and corners */
static void straighten(const Point *p, int n, float grey /* squared */, int closed, int first, int last, Chain *c)
{
	static double sx[MOSTPOINTS], sy[MOSTPOINTS], xx[MOSTPOINTS], yy[MOSTPOINTS], xy[MOSTPOINTS], cost[MOSTPOINTS]; static int from[MOSTPOINTS], k[MOSTPOINTS]; int i, j, m = 0;
	sx[0] = sy[0] = xx[0] = yy[0] = xy[0] = 0;
	for (i = 0; i < n; i++) { const double x = p[i].x, y = p[i].y; sx[i + 1] = sx[i] + x; sy[i + 1] = sy[i] + y; xx[i + 1] = xx[i] + x * x; yy[i + 1] = yy[i] + y * y; xy[i + 1] = xy[i] + x * y; }
	for (cost[0] = 0, i = 1; i < n; i++) for (cost[i] = 1e30, j = i - 1; j >= 0 && j >= i - 400; j--) {
		const double dx = p[i].x - p[j].x, dy = p[i].y - p[j].y, l = dx * dx + dy * dy; const int q = i - j - 1; double e = 0;
		if (q && l < 1e-6) continue;
		if (q) {
			const double ax = p[j].x, ay = p[j].y, X = sx[i] - sx[j + 1], Y = sy[i] - sy[j + 1];
			e = (dy * dy * (xx[i] - xx[j + 1] - 2 * ax * X + q * ax * ax) - 2 * dx * dy * (xy[i] - xy[j + 1] - ax * Y - ay * X + q * ax * ay) + dx * dx * (yy[i] - yy[j + 1] - 2 * ay * Y + q * ay * ay)) / l * grey;
		}
		if (cost[j] + e + CORNER / 3 < cost[i]) cost[i] = cost[j] + e + CORNER / 3, from[i] = j;
		if (e > 8 * CORNER) break;
	}
	for (i = n - 1; i; i = from[i]) k[m++] = i;
	c->first = nat; at[nat++] = first;
	while (m-- > 1) { const int v = new_corner(p[k[m]]); if (corner[v].x == corner[at[nat - 1]].x && corner[v].y == corner[at[nat - 1]].y) { ncorners--; continue; } at[nat++] = v; }
	at[nat++] = closed ? first : last; c->n = nat - c->first;
}
static void walk(int x, int y, int d, int closed)
{
	static Point p[MOSTPOINTS]; const int from = y * (W + 1) + x, x0 = x, y0 = y; int a, b, i, n = !closed, first, last; Chain *const c = chain + nchains; float half;
	edge(x, y, d, &a, &b); half = (level_of(a) + level_of(b)) * (255 / 62.f);
	p[0].x = x; p[0].y = y;
	for (;;) {
		*mark(x, y, d) = 1; p[n++] = where(x, y, d, half); x += DX[d]; y += DY[d];
		if (closed && x == x0 && y == y0) break;
		if (edges(x, y) != 2) break;
		for (i = 0; i < 4; i++) { int e, f; if (i != (d ^ 2) && edge(x, y, i, &e, &f)) break; }
		d = i;
	}
	if (level_of(a) == level_of(b)) return;
	if (closed) { p[n++] = p[0]; first = last = new_corner(p[0]); }
	else {
		const int to = y * (W + 1) + x;
		p[n].x = x; p[n].y = y; n++;
		/* at the picture's edge an outline goes on straight; at the left one all go to where the outline of that edge is */
		for (i = 0; i < 2; i++) { Point *const e = p + (i ? n - 1 : 0), *const next = p + (i ? n - 2 : 1); if (e->x == 0) { e->x = -2; if (next->x > 0) e->y = next->y; } else if (e->y == 0 || e->y == H) e->x = next->x; else if (e->x == W) e->y = next->y; }
		for (i = 0; i < 2; i++) { const int k = i ? to : from; Point *const e = p + (i ? n - 1 : 0); if (corner_of[k] < 0 || e->x >= 0 && (e->y == 0 || e->y == H || e->x == W)) corner_of[k] = new_corner(*e); else if (e->x == -2 && p[1].x > 0) corner[corner_of[k]].y = lrintf(2 * e->y); if (i) last = corner_of[k]; else first = corner_of[k]; }
	}
	if (nchains == MOSTCHAINS) exit(3);
	c->closed = closed; c->a = a; c->b = b; c->soft = 0; nchains++;
	straighten(p, n, grey_of(c) * grey_of(c) * in_the_dark((level_of(a) > level_of(b) ? level_of(a) : level_of(b)) * (255 / 31.f)), closed, first, last, c);
}

/* ------------------------------------------------------------------ better ones */
/* the pieces at a corner, of all outlines that have it */
typedef struct { int chain, i; } Use;
static int use_from[MOSTCORNERS + 1]; static Use use[4 * MOSTCORNERS];
static void find_uses(void)
{
	int c, i;
	memset(use_from, 0, (ncorners + 1) * sizeof *use_from);
	for (c = 0; c < nchains; c++) for (i = 0; i < chain[c].n; i++) use_from[at[chain[c].first + i] + 1]++;
	for (i = 0; i < ncorners; i++) use_from[i + 1] += use_from[i];
	{ static int n[MOSTCORNERS]; memset(n, 0, ncorners * sizeof *n); for (c = 0; c < nchains; c++) for (i = 0; i < chain[c].n; i++) { const int v = at[chain[c].first + i]; use[use_from[v] + n[v]++] = (Use){ c, i }; } }
}
static void draw_at(int v, float sign)
{
	int u;
	for (u = use_from[v]; u < use_from[v + 1]; u++) {
		const Chain *const c = chain + use[u].chain; const int *const k = at + c->first, i = use[u].i; const float grey = sign * grey_of(c);
		if (i) draw(corner[k[i - 1]], corner[k[i]], grey, c->soft);
		if (i + 1 < c->n) draw(corner[k[i]], corner[k[i + 1]], grey, c->soft);
	}
}
static float moved(int v, Corner to, int keep)
{
	const Corner was = corner[v]; float less;
	draw_at(v, -1); corner[v] = to; draw_at(v, 1); less = end_(keep);
	if (!keep) corner[v] = was;
	return less;
}
static int move_corners(void)
{
	int v, moves = 0;
	for (v = 0; v < ncorners; v++) {
		const Corner c = corner[v]; Corner best = c; float most = BITS / 2; int i, j, around;
		if (use_from[v] == use_from[v + 1]) continue;
		for (around = 0; around < 3; around++) {
			const Corner mid = best;
			for (j = -1; j <= 1; j++) for (i = -1; i <= 1; i++) {
				const Corner to = { mid.x + i, mid.y + j }; float less;
				if (!i && !j || i && (c.x < 0 || c.x == 2 * W) || j && (c.y == 0 || c.y == 2 * H) || c.x >= 0 && to.x < 0 || to.x > 2 * W || to.y < 0 || to.y > 2 * H || abs(to.x - c.x) > 3 || abs(to.y - c.y) > 3) continue;
				if ((less = moved(v, to, 0)) > most) most = less, best = to;
			}
			if (best.x == mid.x && best.y == mid.y) break;
		}
		if (best.x != c.x || best.y != c.y) moved(v, best, 1), moves++;
	}
	return moves;
}
/* leaves out the corners that are not worth their bits */
static int drop_corners(void)
{
	int c, dropped = 0;
	for (c = 0; c < nchains; c++) {
		Chain *const h = chain + c; int *const k = at + h->first, i; const float grey = grey_of(h);
		for (i = 1; i + 1 < h->n && h->n > (h->closed ? 4 : 2); i++) {
			draw(corner[k[i - 1]], corner[k[i]], -grey, h->soft); draw(corner[k[i]], corner[k[i + 1]], -grey, h->soft); draw(corner[k[i - 1]], corner[k[i + 1]], grey, h->soft);
			if (end_(0) < -CORNER) continue;
			draw(corner[k[i - 1]], corner[k[i]], -grey, h->soft); draw(corner[k[i]], corner[k[i + 1]], -grey, h->soft); draw(corner[k[i - 1]], corner[k[i + 1]], grey, h->soft); end_(1);
			memmove(k + i, k + i + 1, (h->n - i - 1) * sizeof *k); h->n--; dropped++; i--;
		}
	}
	return dropped;
}
static void find_softs(void)
{
	int c, s;
	for (c = 0; c < nchains; c++) {
		Chain *const h = chain + c; const float grey = grey_of(h); float most = BITS; int best = h->soft;
		for (s = 0; s < SOFTS; s++) if (s != h->soft) { float less; draw_chain(h, -grey, h->soft); draw_chain(h, grey, s); if ((less = end_(0)) > most) most = less, best = s; }
		if (best != h->soft) { draw_chain(h, -grey, h->soft); draw_chain(h, grey, best); h->soft = best; end_(1); }
	}
}
/* small areas are often darker or brighter than their mean: thin ones are drawn softer than they are */
static void draw_area(int a, int by) { int c; for (c = 0; c < nchains; c++) { const Chain *const h = chain + c; if (h->a == a || h->b == a) draw_chain(h, (h->a == a ? by : -by) * (255 / 31.f), h->soft); } }
static void find_levels(void)
{
	int c;
	static int seen[N], round; round++;
	for (c = 0; c < 2 * nchains; c++) {
		const int a = c & 1 ? chain[c >> 1].a : chain[c >> 1].b; int by, k;
		if (a == BASE || size[a] > 4000 || seen[a] == round) continue;
		seen[a] = round;
		for (by = -1; by <= 1; by += 2) {
			for (k = 0; k < 8 && level[a] + by >= 0 && level[a] + by <= 31; k++) { draw_area(a, by); if (end_(0) <= BITS / 4) break; draw_area(a, by); end_(1); level[a] += by; }
			if (k) break;
		}
	}
}

/* ------------------------------------------------------------------ */
static void put(int v) { putchar(v >> 8 & 255); putchar(v & 255); }
/* film[] as outlines; gives the clocks */
static float outlines(void)
{
	int x, y, d, i, c, n, rows = 0, corners = 0;
	sharpen(); weigh(); make_areas();
	for (i = 0; i < N; i++) if (area[i] == i) level[i] = lrint(sum[i] / size[i] * 31 / 255);
	{ int on[32] = { 0 }; for (y = 0; y < H; y++) on[level[area[y * W]]]++; for (base = i = 0; i < 32; i++) if (on[i] > on[base]) base = i; }
	memset(walked, 0, sizeof walked); memset(corner_of, -1, sizeof corner_of); ncorners = nat = nchains = 0; begin();
	for (y = 0; y <= H; y++) for (x = 0; x <= W; x++) { int a, b; n = edges(x, y); if (n && n != 2) for (d = 0; d < 4; d++) if (edge(x, y, d, &a, &b) && !*mark(x, y, d)) walk(x, y, d, 0); }
	for (y = 0; y <= H; y++) for (x = 0; x <= W; x++) { int a, b; for (d = 0; d < 2; d++) if (edge(x, y, d, &a, &b) && !*mark(x, y, d)) walk(x, y, d, 1); }
	for (i = 0; i < N; i++) drawn[i] = base * (255 / 31.f);
	for (c = 0; c < nchains; c++) draw_chain(chain + c, grey_of(chain + c), chain[c].soft);
	end_(1);
	for (i = 0; i < 3; i++) { find_softs(); find_levels(); find_uses(); move_corners(); if (!drop_corners() && i) break; }
	find_uses(); move_corners();
	for (c = 0; c < nchains; c++) if (level_of(chain[c].a) != level_of(chain[c].b)) for (i = 0; i + 1 < chain[c].n; i++) {
		const int p = corner[at[chain[c].first + i]].y, q = corner[at[chain[c].first + i + 1]].y;
		if (p != q) rows += ((p > q ? p : q) + 1 >> 1) - ((p < q ? p : q) >> 1), corners++;
	}
	return .475f + 315e-6f * rows + 853e-6f * corners;      /* within 3 % of tools/costs.py for the dear ones */
}
int main(int argc, char **v)
{
	FILE *const f = argc > 4 ? fopen(v[1], "rb") : NULL; int p, i, c;
	double all = 0; long corners = 0, chains = 0; int coarser = 0;
	if (!f) return fprintf(stderr, "vector film.gray first count step\n"), 1;
	for (p = 0; p < atoi(v[3]); p++) {
		double e = 0; int n = 0; float fine, clocks; const int number = atoi(v[2]) + p * atoi(v[4]);
		const long picture = lrint(number * 60. / FILM_RATE);
		BITS = getenv("BITS") ? atof(getenv("BITS")) : number >= GLOW && number < GLOW_END ? 200 : 1500;
		if (fseek(f, picture * N, SEEK_SET) || fread(film, 1, N, f) != N) memset(film, 0, N);
		fine = BITS; clocks = outlines();
		while (clocks > SMOOTH && BITS < WORTH * fine) { BITS *= 1.25f; clocks = outlines(); }
		if (clocks > SMOOTH && BITS > fine) for (BITS = fine; (clocks = outlines()) > MOST; ) BITS *= 1.25f;
		if (BITS > fine) coarser++;
		for (n = c = 0; c < nchains; c++) n += level_of(chain[c].a) != level_of(chain[c].b);
		put(base); put(n);
		for (c = 0; c < nchains; c++) {         /* the brighter side is always the same: so the step needs no sign */
			const Chain *const h = chain + c; const int step = level_of(h->a) - level_of(h->b), *const k = at + h->first;
			if (!step) continue;
			put(abs(step)); put(h->soft); put(h->closed); put(h->n);
			for (i = 0; i < h->n; i++) { const int j = k[step < 0 ? h->n - 1 - i : i]; put(corner[j].x); put(corner[j].y); }
			corners += h->n - 1; chains++;
		}
		for (i = 0; i < N; i++) e += sqrtf(square_off(drawn[i], film[i]));
		all += e / N;
#ifdef LOOK_AT
		{ static FILE *o; int x, y; static u8 row[2 * W]; if (!o) o = fopen("look.gray", "wb"); for (y = 0; y < H; y++) { for (x = 0; x < W; x++) { const float g = drawn[y * W + x]; row[x] = film[y * W + x]; row[W + x] = g < 0 ? 0 : g > 255 ? 255 : g; } fwrite(row, 1, 2 * W, o); } fflush(o); }
		fprintf(stderr, "%ld: %d outlines, mean %.2f\n", picture, n, e / N);
#endif
	}
	fprintf(stderr, "%s, %s pictures: mean difference %.3f, %.0f outlines and %.0f corners a picture, %d made coarser\n", v[2], v[3], all / p, (double)chains / p, (double)corners / p, coarser);
	return 0;
}
