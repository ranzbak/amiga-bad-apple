/* pack badapple.dat outlines... : the outlines of tools/vector.c, in the order of the pictures, as the data file: docs/data.md */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/film.h"
#include "../src/format.h"

enum { MOST = 16384 };
typedef struct { int step, soft, closed, n, used; const short *xy; } Outline;
static Outline outline[MOST];
static u8 *in; static long in_size;
static u8 *out; static long bits_out;           /* 0 in the first round: only the codes are counted */
static long counts[4][CORNERS]; static u8 lengths[4][CORNERS]; static u32 code[4][CORNERS];
static const int many[4] = { CORNERS, STARTS, STEPS, SOFTS }, limit[4] = { LOOK, 8, 8, 8 };

static void put(u32 v, int n) { while (n--) { if (v >> n & 1) out[bits_out >> 3] |= 128 >> (bits_out & 7); bits_out++; } }
static void put_code(int table, int k) { counts[table][k]++; if (out) put(code[table][k], lengths[table][k]); }
static void raw(u32 v, int n) { if (out) put(v & (1u << n) - 1, n); }
static int class_of(int v) { int c = 0; while (v) c++, v >>= 1; return c; }

/* Huffman's codes; if one is too long the counts are made more alike */
static void make_code(int table)
{
	const int n = many[table]; int i, l, longest; u32 at = 0; static long w[2 * CORNERS]; static int up[2 * CORNERS];
	static long c[CORNERS];
	memcpy(c, counts[table], n * sizeof *c);
	for (;;) {
		int m = n, live = 0;
		for (i = 0; i < n; i++) { w[i] = c[i]; up[i] = -1; live += c[i] > 0; }
		if (live == 1) for (i = 0; i < n; i++) if (!c[i]) { w[i] = 1; break; }
		for (;; m++) {
			int a = -1, b = -1;
			for (i = 0; i < m; i++) if (w[i] && up[i] < 0) { if (a < 0 || w[i] < w[a]) b = a, a = i; else if (b < 0 || w[i] < w[b]) b = i; }
			if (b < 0) break;
			w[m] = w[a] + w[b]; up[m] = -1; up[a] = up[b] = m;
		}
		for (longest = i = 0; i < n; i++) { int k = i; for (l = 0; up[k] >= 0; k = up[k]) l++; lengths[table][i] = l; if (l > longest) longest = l; }
		if (longest <= limit[table]) break;
		for (i = 0; i < n; i++) if (c[i]) c[i] = c[i] / 2 + 1;
	}
	for (l = 1; l <= limit[table]; l++) for (i = 0; i < n; i++) if (lengths[table][i] == l) { code[table][i] = at >> limit[table] - l; at += 1 << limit[table] - l; }
}

static int x_of(const Outline *o, int i) { return o->xy[2 * i]; }
static int y_of(const Outline *o, int i) { return o->xy[2 * i + 1]; }
static int joins(const Outline *a, const Outline *b) { return x_of(a, a->n - 1) == x_of(b, 0) && y_of(a, a->n - 1) == y_of(b, 0); }
static const Outline *sorted;
static int by_start(const void *p, const void *q) { const int a = *(const int *)p, b = *(const int *)q, d = y_of(sorted + a, 0) - y_of(sorted + b, 0); return d ? d : x_of(sorted + a, 0) - x_of(sorted + b, 0); }

static int g2(long at) { return (short)(in[at] << 8 | in[at + 1]); }
static long picture(long at)
{
	static short room[4 * 65536]; static int start[MOST], next[MOST]; int n = g2(at + 2), base = g2(at), i, k, nstarts = 0, y = 0, round, left = 0, up = 0; short *xy = room;
	at += 4;
	for (i = 0; i < n; i++) {
		Outline *const o = outline + i; int first = 0;
		o->step = g2(at); o->soft = g2(at + 2); o->closed = g2(at + 4); o->n = g2(at + 6); at += 8; o->used = 0; o->xy = xy;
		if (o->closed) { o->n--; for (k = 0; k < o->n; k++) if (g2(at + 4 * k + 2) < g2(at + 4 * first + 2)) first = k; }       /* its upper corner first; it is not there twice */
		for (k = 0; k < o->n; k++) { const long c = at + 4 * ((first + k) % o->n); *xy++ = g2(c); *xy++ = g2(c + 2); }
		at += 4 * (o->n + o->closed);
	}
	/* what goes on where another one ends comes right after it. First from the places where more begin than end */
	for (round = 0; round < 2; round++) for (i = 0; i < n; i++) {
		int at_ = i, more = 0;
		if (outline[i].used) continue;
		for (k = 0; k < n && !round; k++) if (!outline[k].closed && !outline[k].used && !outline[i].closed) more += (x_of(outline + k, 0) == x_of(outline + i, 0) && y_of(outline + k, 0) == y_of(outline + i, 0)) - joins(outline + k, outline + i);
		if (!round && more <= 0 && !outline[i].closed) continue;
		start[nstarts++] = i;
		for (;;) {
			outline[at_].used = 1; next[at_] = -1;
			if (outline[at_].closed) break;
			for (k = 0; k < n; k++) if (!outline[k].used && !outline[k].closed && joins(outline + at_, outline + k)) break;
			if (k == n) break;
			next[at_] = k; at_ = k;
		}
	}
	sorted = outline; qsort(start, nstarts, sizeof *start, by_start);
	raw(base, 5);
	for (i = 0; i < nstarts; i++) for (k = start[i]; k >= 0; k = next[k]) {
		const Outline *const o = outline + k; int j;
		if (k != start[i]) put_code(1, S_ON);
		else { const int d = y_of(o, 0) - y, c = class_of(d); put_code(1, c); if (c) raw(d, c - 1); raw(x_of(o, 0) + LEFT, 11); y = y_of(o, 0); }
		put_code(2, o->step); put_code(3, o->soft);
		for (j = 1; j < o->n; j++) {
			const int dx = x_of(o, j) - x_of(o, j - 1), dy = y_of(o, j) - y_of(o, j - 1), across = class_of(abs(dx)), down = class_of(abs(dy)); int turns = 0;
			if (dx && left != (dx < 0)) turns = 1, left = dx < 0;
			if (dy && up != (dy < 0)) turns |= 2, up = dy < 0;
			put_code(0, across + BIG * (down + BIG * turns));
			if (across) raw(abs(dx), across - 1);
			if (down) raw(abs(dy), down - 1);
		}
		put_code(0, o->closed ? C_CLOSE : C_END);
	}
	put_code(1, S_LAST);
	return at;
}
static void put4(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
int main(int argc, char **v)
{
	int i, k, round, pictures = 0, same = 0; long at, used[4] = { 0 }, extra; FILE *f;
	if (argc < 3) return fprintf(stderr, "pack badapple.dat outlines...\n"), 1;
	for (i = 2; i < argc; i++) {
		long n; if (!(f = fopen(v[i], "rb"))) return fprintf(stderr, "no %s\n", v[i]), 1;
		fseek(f, 0, SEEK_END); n = ftell(f); rewind(f); in = realloc(in, in_size + n); if (fread(in + in_size, 1, n, f) != (size_t)n) return 1;
		in_size += n; fclose(f);
	}
	for (round = 0; round < 2; round++) {
		static u32 place[1 << 20]; long was = -1, was_n = 0;
		if (round) {
			u8 *p = out = calloc(1, in_size + (1 << 20));
			put4(p, MAGIC); put4(p + 4, pictures); put4(p + 8, HEAD + LENGTHS); p += HEAD;
			for (i = 0; i < 4; i++) { make_code(i); memcpy(p, lengths[i], many[i]); p += many[i]; for (k = 0; k < many[i]; k++) used[i] += counts[i][k] * lengths[i][k]; }
			bits_out = 8 * (HEAD + LENGTHS + 4l * pictures);
		}
		for (at = 0, pictures = same = 0; at < in_size; pictures++) {
			long end = at + 4; for (i = g2(at + 2); i--; ) end += 8 + 4 * g2(end + 6);
			if (was >= 0 && was_n == end - at && !memcmp(in + was, in + at, was_n)) { same++; if (pictures) place[pictures] = place[pictures - 1]; }
			else { bits_out = bits_out + 7 & ~7l; place[pictures] = bits_out >> 3; if (picture(at) != end) return fprintf(stderr, "picture %d is broken\n", pictures), 1; }
			was = at; was_n = end - at; at = end;
			if (round) put4(out + HEAD + LENGTHS + 4 * pictures, place[pictures]);
		}
	}
	bits_out = (bits_out + 7 & ~7l) + 64;           /* the player reads ahead */
	if (!(f = fopen(v[1], "wb")) || fwrite(out, 1, bits_out >> 3, f) != (size_t)(bits_out >> 3) || fclose(f)) return perror(v[1]), 1;
	extra = bits_out / 8; for (i = 0; i < 4; i++) extra -= used[i] / 8;
	printf("%d pictures (%d as the one before), %ld bytes: codes of corners %ld, starts %ld, steps %ld, softness %ld, the rest %ld\n", pictures, same, bits_out / 8, used[0] / 8, used[1] / 8, used[2] / 8, used[3] / 8, extra);
	return 0;
}
