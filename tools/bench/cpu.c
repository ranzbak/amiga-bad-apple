/* What a picture costs when the CPU draws it: cpu_picture(), on the simulated core. All pictures of the list are drawn one after the other into three buffers, as in a show; the first three find a card that is not known.
   It logs clocks and checksums; on the PC (HOST) it gives names, with what src/cpu.h and src/film.h count, and the same checksums: bench.sh puts them side by side */
#include "../../src/cpu.c"
static const short pictures[] = { PICTURES };
enum { N = sizeof pictures / sizeof *pictures, LONGS = W / 2 };
static void make(int i, u32 *card) { cpu_picture(pictures[i] / (float)FILM_RATE, card + i % 3 * (H * LONGS), 2 * W, i % 3); }
static u32 sum(const u32 *card, int i)  /* of every eighth row: all of them would take as long as the picture. All pixels: tools/cpucheck.py */
{
	u32 s = 0; int x, y;
	for (y = i % 8; y < H; y += 8) for (x = 0; x < LONGS; x++) s = (s << 1 | s >> 31) + CARD(card[(i % 3 * H + y) * LONGS + x]);
	return s;
}
#ifdef HOST
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int n, char **v)
{
	FILE *const f = fopen(v[n - 1], "rb"); u8 *const dat = malloc(DATSIZE); u32 *const card = calloc(3 * H * LONGS, 4); int i, k;
	if (!f || fread(dat, 1, DATSIZE, f) != DATSIZE || !cpu_open(dat, DATSIZE, malloc(CPU_MEMORY))) return 1;
	for (i = 0; i < N; i++) {
		memset(film_counts, 0, sizeof film_counts);
		make(i, card);
		printf("%d %d", pictures[i], cpu_writes); for (k = 0; k < COUNTS; k++) printf(" %d", film_counts[k]);
		printf("|picture|1|%08x\n", sum(card, i));
	}
	return 0;
}
#else
#include "bench_start.h"
#define LOG (*(volatile u32 *)0x0100F104)
#define SCREEN ((u32 *)0x01A00000)        /* not cached; cardsim.sh gives writes here clocks of their own */
static u32 clock_(void) { __asm__ volatile("nop"); return *(volatile u32 *)0x0100F2AC; }
int main(void)
{
	static u32 memory[CPU_MEMORY / 4 + 16]; int i;
	if (!cpu_open((void *)0x200000, DATSIZE, (void *)((u32)memory + 63 & ~63))) return 1;
	for (i = 0; i < N; i++) {
		u32 t;
		if (i == N - 1) stamp();        /* PROFILE: the last one */
		t = clock_(); make(i, SCREEN); t = clock_() - t;
		if (i == N - 1) stamp();
		LOG = 0; LOG = t; LOG = sum(SCREEN, i);
	}
	return 0;
}
#endif
