/* broken_test badapple.dat : the file with bytes changed or cut off at random: the player must stay inside its memory and give whole rows. Built with sanitizers */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/film.h"

static Span *span; static u16 *row; static int wrong, dots, next;
static void look(int from, int to)
{
	int y, k;
	if (from != next || to <= from || to > H) wrong = 1;
	next = to;
	for (y = from; y < to; y++) { int w = 0; for (k = row[y]; k < row[y + 1]; k++) {
		const int n = span_n(span[k]), grey = span[k] >> 16, last = grey + (n - 1) * span_step(span[k]);
		w += n;
		if (n > 2 && last >> 16) dots = 1;              /* the engine's light is 16 bits; two pixels are any two greys, around the end or not */
	} if (w != W || row[y + 1] > FEWSPANS) wrong = 1; }
}
static u32 seed = 1;
static u32 any(u32 n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed % n; }
int main(int n, char **v)
{
	FILE *const f = n > 1 ? fopen(v[1], "rb") : NULL; static u8 *good; long all; int round, opened = 0, drawn = 0, i;
	static void *memory;
	memory = malloc(FILM_MEMORY); span = malloc(FEWSPANS * sizeof *span); row = malloc((H + 1) * 2);
	if (!f) return 1;
	fseek(f, 0, SEEK_END); all = ftell(f); rewind(f); good = malloc(all); if (fread(good, 1, all, f) != (size_t)all) return 1;
	for (round = 0; round < 60; round++) {
		/* the pictures' own bytes, sometimes the head's, too; and the end cut off, so that a read behind it is seen */
		const u32 size = round % 3 ? all - any(all / 2) : any(4) ? all : any(2000); u8 *const dat = malloc(size ? size : 1); int pictures;
		memcpy(dat, good, size);
		{ const u32 from = round & 1 ? 0 : size / 2; for (i = size / 200; i--; ) dat[from + any(size - from)] = any(256); }
		if (size > 12 && round % 5) memcpy(dat, good, 12);
		if ((pictures = film_open(dat, size, memory))) {
			opened++;
			for (i = 0; i < 40; i++, drawn++) {
				next = 0; film_picture(i < 2 ? i * (pictures + 1) - 1 : (int)any(pictures), 0, 255 << 8, span, row, look);
				if (dots) return printf("a grey goes past black or white\n"), 1;
				if (wrong || next != H) return printf("rows are not whole\n"), 1;
			}
		}
		free(dat);
	}
	printf("60 broken files: %d opened, %d pictures drawn\n", opened, drawn);
	return !opened;
}
