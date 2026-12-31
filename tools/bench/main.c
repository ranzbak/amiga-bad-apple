/* What the CPU does for a picture: engine_picture(), on the simulated core. It logs clocks and checksums, on the PC (HOST) names and the same checksums: bench.sh puts them side by side.
   Cold: with empty caches; warm: after the picture before. After Garden's (e242b08) */
#include "../../src/engine.c"
static const short pictures[] = { PICTURES };
static void make(int number) { engine_picture(number / (float)FILM_RATE, 0, 1280); }
static u32 sum(void)                    /* of the last part */
{
	u32 s = 0; int i;
	for (i = 0; i < row[H]; i++) s = (s << 1 | s >> 31) + span[i];
	for (i = from_; i < H; i++) s = (s << 1 | s >> 31) + row[i];
	return s;
}
#ifdef HOST
#include <stdio.h>
#include <stdlib.h>
int main(int n, char **v)
{
	FILE *const f = fopen(v[n - 1], "rb"); u8 *const dat = malloc(DATSIZE); unsigned i;
	if (!f || fread(dat, 1, DATSIZE, f) != DATSIZE) return 1;
	seen_mem = calloc(1, SEEN_BYTES);
	if (!engine_open(dat, DATSIZE, malloc(ENGINE_MEMORY), seen_mem)) return 1;
	for (i = 0; i < sizeof pictures / 2; i++) { make(pictures[i]); printf("%d|picture|1|%08x\n", pictures[i], sum()); }
	return 0;
}
#else
#include "bench_start.h"
#define LOG (*(volatile u32 *)0x0100F104)
static u32 clock_(void) { __asm__ volatile("nop"); return *(volatile u32 *)0x0100F2AC; }
int main(void)
{
	static u32 memory[ENGINE_MEMORY / 4 + 4], texture[ENGINE_TEXTURE / 4]; unsigned i, j;
	if (!engine_open((void *)0x200000, DATSIZE, (void *)((u32)memory + 15 & ~15), texture)) return 1;
	for (i = 0; i < sizeof pictures / 2; i++) {
		u32 t, c[2] = { 0, 0 };
		for (j = ONLY_WARM; j < 2; j++) {
			if (pictures[i]) make(pictures[i] - 1);
			if (!j) __asm__ volatile("nop\n cpusha %bc\n nop");
			else stamp();
			t = clock_(); make(pictures[i]); c[j] = clock_() - t;
			if (j) stamp();
		}
		LOG = c[0]; LOG = c[1]; LOG = sum();
	}
	return 0;
}
#endif
