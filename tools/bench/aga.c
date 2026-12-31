/* What the CPU does for a picture for AGA: aga_picture(), on the simulated core; as main.c does it for the 3D engine. The planes are a few longs in the cache, so what the way to chip RAM takes is not in it:
   build/playaga says how many longs go there. Each picture comes as in the film: the buffer has the one three before it, and the one just before went into another. After Garden's (e242b08) */
#include "../../src/aga.c"
static const short pictures[] = { PICTURES };
static Buffer buffer[2];
static u32 sum(const Buffer *b)
{
	u32 s = b->longs; int i;
	for (i = 0; i < AGA_CELLS * AGA_H; i++) s = (s << 1 | s >> 31) + b->was[i];
	return s;
}
static void planes(void) { static u32 to[2][AGA_CELLS]; int i, k; for (i = 0; i < 2; i++) { for (k = 0; k < DEPTH; k++) buffer[i].plane[k] = to[i]; aga_buffer(buffer + i); } }
static void before(int n) { aga_picture(n - 3, buffer); aga_picture(n - 1, buffer + 1); }
#ifdef HOST
#include <stdio.h>
#include <stdlib.h>
int main(int n, char **v)
{
	FILE *const f = fopen(v[n - 1], "rb"); u8 *const dat = malloc(DATSIZE); unsigned i;
	if (!f || fread(dat, 1, DATSIZE, f) != DATSIZE || !aga_open(dat, DATSIZE, malloc(AGA_MEMORY))) return 1;
	planes();
	for (i = 0; i < sizeof pictures / 2; i++) { before(pictures[i]); aga_picture(pictures[i], buffer); printf("%d|picture|1|%08x\n", pictures[i], sum(buffer)); }
	return 0;
}
#else
#include "bench_start.h"
#define LOG (*(volatile u32 *)0x0100F104)
static u32 clock_(void) { __asm__ volatile("nop"); return *(volatile u32 *)0x0100F2AC; }
int main(void)
{
	static u32 memory[AGA_MEMORY / 4 + 4]; unsigned i;
	if (!aga_open((void *)0x200000, DATSIZE, (void *)((u32)memory + 15 & ~15))) return 1;
	planes();
	for (i = 0; i < sizeof pictures / 2; i++) {
		u32 t;
		before(pictures[i]); stamp(); t = clock_(); aga_picture(pictures[i], buffer); t = clock_() - t; stamp();
		LOG = 0; LOG = t; LOG = sum(buffer);
	}
	return 0;
}
#endif
