/* play badapple.dat first count step > raw pictures of 640x480 bytes of grey: the player's own code, with the model of the engine. first, step: in the file's pictures, 50 a second.
   play badapple.dat first count step costs : instead what each asks of the engine: picture, clocks, spans, pixels; and of the CPU: the counts of src/film.h.
   play badapple.dat first count step cpu : the same when the CPU draws (src/cpu.c), one picture after the other into three buffers: picture, writes to the card; and the counts.
   play badapple.dat first count step half : pictures of 320x240 (film_picture_half()), as a CPU would draw them */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/cpu.h"
int film_open_half(const void *dat, u32 size, void *memory);
void film_picture_half(int number, int black, int white, Span *span, u16 *row, void draw(int from, int to));
static u8 out[W * H]; static Span span[FEWSPANS]; static u16 row[H + 1];
static void by_cpu(int from, int to)
{
	int y, i, k;
	for (y = from; y < to; y++) { u8 *p = out + y * (W / 2); for (i = row[y]; i < row[y + 1]; i++) { u16 g = span_grey(span[i]); for (k = span_n(span[i]); k--; g += span_step(span[i])) *p++ = g >> 8; } }
}

int main(int n, char **v)
{
	FILE *const f = n > 4 ? fopen(v[1], "rb") : NULL; const int half = n > 5 && !strcmp(v[5], "half"), cpu = n > 5 && !strcmp(v[5], "cpu"), costs = n > 5 && !half && !cpu;
	long size; u8 *dat; int i, p;
	if (!f) return fprintf(stderr, "play badapple.dat first count step [costs|cpu|half]\n"), 1;
	fseek(f, 0, SEEK_END); size = ftell(f); rewind(f); dat = malloc(size); if (fread(dat, 1, size, f) != (size_t)size) return 1;
	seen_mem = calloc(1, SEEN_BYTES);
	if (!(half ? film_open_half(dat, size, malloc(FILM_MEMORY)) : cpu ? cpu_open(dat, size, malloc(CPU_MEMORY)) : engine_open(dat, size, malloc(ENGINE_MEMORY), seen_mem + (1 << 20)))) return fprintf(stderr, "not the file\n"), 1;
	engine_idle = costs;
	for (p = 0; p < atoi(v[3]); p++) {
		const int number = atoi(v[2]) + p * atoi(v[4]);
		if (half) { film_picture_half(number, 0, 255 << 8, span, row, by_cpu); fwrite(out, W * H / 4, 1, stdout); continue; }
		memset(film_counts, 0, sizeof film_counts);
		if (cpu) {
			cpu_picture(number / (float)FILM_RATE, seen_mem + p % 3 * (2 * W * H), 2 * W, p % 3);
			printf("%d %d", number, cpu_writes); for (i = 0; i < COUNTS; i++) printf(" %d", film_counts[i]); puts(""); continue;
		}
		engine_picture(number / (float)FILM_RATE, SEEN_AT, 2 * W); engine_run();
		if (costs) { printf("%d %.0f %d %d", number, engine_clocks, engine_spans, engine_pixels); for (i = 0; i < COUNTS; i++) printf(" %d", film_counts[i]); puts(""); continue; }
		for (i = 0; i < W * H; i++) { const int c = seen_mem[2 * i] << 8 | seen_mem[2 * i + 1], g = c >> 5 & 63, rb = (c >> 11) + (c & 31); out[i] = (rb * 255 * 206 / 62 + g * 255 * 306 / 63 + 256) >> 9; }
		fwrite(out, sizeof out, 1, stdout);
	}
	return 0;
}
