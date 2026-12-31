/* playaga badapple.dat first count step > raw pictures of 320x240 bytes of grey: the player's own code for AGA, seen through the planes and the palette. first, step: in the file's pictures, 50 a second.
   playaga badapple.dat first count step costs : instead what each asks of the CPU: picture, longs written to chip RAM, cells of more than one colour, pixels in ramps, and the counts of src/film.h.
   There are three buffers in turn, as in the program, so the longs are those of a film at 50 / step pictures a second. After Garden's (e242b08) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/aga.h"
extern int film_counts_half[COUNTS], aga_mixed, aga_pixels;

int main(int n, char **v)
{
	static u8 out[AGA_W * AGA_H]; static Buffer buffer[3]; const int costs = n > 5 && !strcmp(v[5], "costs");
	FILE *const f = n > 4 ? fopen(v[1], "rb") : NULL; long size; u8 *dat; int i, p, k;
	if (!f) return fprintf(stderr, "playaga badapple.dat first count step [costs]\n"), 1;
	fseek(f, 0, SEEK_END); size = ftell(f); rewind(f); dat = malloc(size); if (fread(dat, 1, size, f) != (size_t)size) return 1;
	if (!aga_open(dat, size, malloc(AGA_MEMORY))) return fprintf(stderr, "not the file\n"), 1;
	for (i = 0; i < 3; i++) { Buffer *const b = buffer + i; for (k = 0; k < DEPTH; k++) b->plane[k] = malloc(AGA_W * AGA_H / 8); b->pitch = AGA_CELLS; aga_buffer(b); }
	for (p = 0; p < atoi(v[3]); p++) {
		const int number = atoi(v[2]) + p * atoi(v[4]); Buffer *const b = buffer + p % 3;
		memset(film_counts_half, 0, sizeof film_counts_half); aga_mixed = aga_pixels = 0;
		aga_picture(number, b);
		if (costs) { printf("%d %d %d %d", number, b->longs, aga_mixed, aga_pixels); for (i = 0; i < COUNTS; i++) printf(" %d", film_counts_half[i]); puts(""); continue; }
		for (i = 0; i < AGA_W * AGA_H; i++) {
			int c = 0;
			for (k = 0; k < DEPTH; k++) c |= (b->plane[k][i / 32] >> (31 - i % 32) & 1) << k;
			out[i] = aga_greys[c];
		}
		fwrite(out, sizeof out, 1, stdout);
	}
	return 0;
}
