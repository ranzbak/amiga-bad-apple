/* cpu_test badapple.dat step : the pictures that the CPU draws (src/cpu.c) have to be the engine's to the pixel, whatever its buffer held before. Six in a row from every step-th picture of the film on */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/cpu.h"

enum { PITCH = 2 * W + 64, BYTES = PITCH * H };
static u32 seed = 1;
static u32 any(u32 n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed % n; }
int main(int n, char **v)
{
	FILE *const f = n > 2 ? fopen(v[1], "rb") : NULL; const int step = n > 2 ? atoi(v[2]) : 0;
	static void *memory[2]; long size; static u8 *dat, *want, *card[3]; int i, k, p, y, pictures, b = 0, drawn = 0; double written = 0;
	if (!f || step < 1) return fprintf(stderr, "cpu_test badapple.dat step\n"), 1;
	fseek(f, 0, SEEK_END); size = ftell(f); rewind(f); dat = malloc(size); if (fread(dat, 1, size, f) != (size_t)size) return 1;
	seen_mem = calloc(1, SEEN_BYTES); want = seen_mem + (1 << 20); memset(want, 0x55, BYTES);
	for (i = 0; i < 3; i++) memset(card[i] = malloc(BYTES), 0x55, BYTES);
	memory[0] = aligned_alloc(64, ENGINE_MEMORY + 63 & ~63); memory[1] = aligned_alloc(64, CPU_MEMORY + 63 & ~63);
	if (!(pictures = engine_open(dat, size, memory[0], seen_mem)) || cpu_open(dat, size, memory[1]) != pictures) return 1;
	for (p = 0; p < pictures; p += step) for (k = 0; k < 6; k++, drawn++) {
		/* and now and then: any picture of the film, the one before again, some left out, rows that somebody else drew in */
		const int kind = any(16), number = kind == 0 ? (int)any(pictures) : kind == 1 ? p + k - 1 : kind == 2 ? p + k + (int)any(60) : p + k;
		b = b == 2 ? 0 : b + 1;
		if (kind == 3) { const int from = any(H - 28); for (y = from; y < from + 28; y++) memset(card[b] + y * PITCH, 0xaa, 2 * W); cpu_forget(b, from, from + 28); }
		engine_picture(number / (float)FILM_RATE, SEES(want), PITCH); engine_run();
		cpu_picture(number / (float)FILM_RATE, card[b], PITCH, b);
		written += 2 * cpu_writes;
		if (2 * cpu_writes > W * H) return printf("%d: more pixels written than there are\n", number), 1;
		for (i = 0; i < BYTES; i++) if (card[b][i] != want[i]) return printf("picture %d, buffer %d: pixel %d of row %d is not the engine's\n", number, b, i % PITCH / 2, i / PITCH), 1;
	}
	printf("%d pictures by the CPU are the engine's to the pixel; %.0f %% of the pixels were written\n", drawn, 100 * written / drawn / (W * H));
	return 0;
}
