/* render MOD.mod SECONDS > out.raw: the module as the board plays it, by src/player.c, 16 bits stereo at 48 kHz.
   Each output sample is the mean of what Paula puts out in that time. A new note starts 0.7 ms after its tick, as in
   Gravity's interrupt (DMA off, wait, DMA on); till then Paula keeps the last value. */
#include <stdio.h>
#include <stdlib.h>
#include "../../src/player.h"

static struct { const signed char *p; double pos, len; int wait, last; } v[4];

static double run(int i, double n)              /* the sum of n samples from here */
{
	double sum = 0;
	while (n > 1e-9) {
		double left = (long)v[i].pos + 1 - v[i].pos, d = left < n ? left : n;
		sum += v[i].p[(long)v[i].pos] * d; v[i].pos += d; n -= d;
		if (v[i].pos >= v[i].len - 1e-9) { v[i].pos = 0; v[i].p = mod_ch[i].lptr; v[i].len = (mod_ch[i].llen ? mod_ch[i].llen : 1) * 2; }
	}
	return sum;
}

int main(int argc, char **argv)
{
	static unsigned char mod[4 << 20];
	FILE *f = argc == 3 ? fopen(argv[1], "rb") : 0;
	double due = 0;
	long n, s;
	int i;

	if (!f || !mod_init(mod, fread(mod, 1, sizeof mod, f))) { fprintf(stderr, "render: no module\n"); return 1; }
	for (n = atof(argv[2]) * 48000, s = 0; s < n; s++) {
		short o[2]; double m[2] = { 0, 0 };
		if (s >= due) {
			due += 2.5 / MOD_TEMPO * 48000;
			mod_tick();
			for (i = 0; i < 4; i++) if (mod_ch[i].trig) {
				v[i].last = v[i].p ? v[i].p[(long)v[i].pos] : 0; v[i].wait = 34;
				v[i].p = mod_ch[i].ptr; v[i].pos = 0; v[i].len = mod_ch[i].len * 2;
			}
		}
		for (i = 0; i < 4; i++) if (v[i].p && mod_ch[i].per) {
			const double d = 3546895. / mod_ch[i].per / 48000;
			m[(i + 1) >> 1 & 1] += (v[i].wait ? v[i].wait--, v[i].last : run(i, d) / d) * mod_ch[i].vol;
		}
		o[0] = m[0] * 2; o[1] = m[1] * 2; fwrite(o, 2, 2, stdout);
	}
	return 0;
}
