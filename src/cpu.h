/* The film's pictures by the CPU, for a card without the 3D engine: docs/cpu.md. The pixels are those of the engine */
#pragma once
#include "engine.h"

enum { KEPT = 16,                       /* long pieces of one grey that are remembered of a row, and one more: a line of the cache */
	CPU_MEMORY = FILM_MEMORY + 4 * FEWSPANS + 1024 + 3 * H * 4 * KEPT };
/* memory: CPU_MEMORY bytes on a multiple of 64, any memory. Else as engine_open() */
int cpu_open(const void *dat, u32 size, void *memory);
/* Draws the picture that is nearest to this time, in seconds, on a card with RGB565, and writes only what changed since the last one in this buffer: 0, 1 or 2. In any order */
void cpu_picture(float time, void *at, int pitch, int buffer);
void cpu_forget(int buffer, int from, int to);  /* somebody else drew in rows from to to - 1 */

#ifdef HOST
extern int cpu_writes;                  /* to the card, for the last picture: two pixels each */
#define WROTE(n) (cpu_writes += (n))
#else
#define WROTE(n) ((void)0)
#endif
