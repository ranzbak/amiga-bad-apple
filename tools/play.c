/* play badapple.dat first count step > raw pictures of 640x480 bytes of grey: the player's own code, with the model of the engine. first, step: in the file's pictures, 50 a second.
   play badapple.dat first count step costs : instead what each asks of the engine: picture, clocks, spans, pixels; and of the CPU: the counts of src/film.h.
   play badapple.dat first count step half : pictures of 320x240 (film_picture_half()), as a CPU would draw them */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/engine.h"
int film_open_half(const void *dat, u32 size, void *memory);
void film_picture_half(int number, int black, int white, Span *span, u16 *row);

int main(int n, char **v)
{
	static u8 out[W * H]; static Span span[MOSTSPANS]; static u16 row[H + 1];
	FILE *const f = n > 4 ? fopen(v[1], "rb") : NULL; const int half = n > 5 && !strcmp(v[5], "half"), costs = n > 5 && !half;
	long size; u8 *dat; int i, p, y;
	if (!f) return fprintf(stderr, "play badapple.dat first count step [costs|half]\n"), 1;
	fseek(f, 0, SEEK_END); size = ftell(f); rewind(f); dat = malloc(size); if (fread(dat, 1, size, f) != (size_t)size) return 1;
	seen_mem = calloc(1, SEEN_BYTES);
	if (!(half ? film_open_half(dat, size, malloc(FILM_MEMORY)) : engine_open(dat, size, malloc(ENGINE_MEMORY), seen_mem + (1 << 20)))) return fprintf(stderr, "not the file\n"), 1;
	for (p = 0; p < atoi(v[3]); p++) {
		const int number = atoi(v[2]) + p * atoi(v[4]);
		if (half) {
			u8 *to = out;
			film_picture_half(number, 0, 255 << 8, span, row);
			for (y = 0; y < H / 2; y++) for (i = row[y]; i < row[y + 1]; i++) { u16 g = span_grey(span[i]); int k; for (k = span_n(span[i]); k--; g += span_step(span[i])) *to++ = g >> 8; }
			fwrite(out, W * H / 4, 1, stdout);
			continue;
		}
		memset(film_counts, 0, sizeof film_counts);
		engine_picture(number / (float)FILM_RATE, SEEN_AT, 2 * W); engine_run();
		if (costs) { printf("%d %.0f %d %d", number, engine_clocks, engine_spans, engine_pixels); for (i = 0; i < COUNTS; i++) printf(" %d", film_counts[i]); puts(""); continue; }
		for (i = 0; i < W * H; i++) { const int c = seen_mem[2 * i] << 8 | seen_mem[2 * i + 1], g = c >> 5 & 63, rb = (c >> 11) + (c & 31); out[i] = (rb * 255 * 206 / 62 + g * 255 * 306 / 63 + 256) >> 9; }
		fwrite(out, sizeof out, 1, stdout);
	}
	return 0;
}
