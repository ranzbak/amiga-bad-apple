/* the module player: speed, notes, effects 9 A C (and 1 2), loops and the end, tick by tick on a module made here */
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "../src/player.h"

static unsigned char m[1084 + 1024 + 2048];
static void cell(int row, int ch, int ins, int per, int eff, int par)
{
	unsigned char *p = m + 1084 + row * 16 + ch * 4;
	p[0] = (ins & 0xF0) | per >> 8; p[1] = per; p[2] = (ins & 15) << 4 | eff; p[3] = par;
}
static void sample(int i, int words, int vol, int loop, int looplen)
{
	unsigned char *h = m + 20 + (i - 1) * 30;
	h[22] = words >> 8; h[23] = words; h[25] = vol; h[26] = loop >> 8; h[27] = loop; h[28] = looplen >> 8; h[29] = looplen;
}
static void ticks(int n) { while (n--) mod_tick(); }

int main(void)
{
	const signed char *s1 = (signed char *)m + 1084 + 1024, *s2 = s1 + 1024;
	int i;

	assert(!mod_init(m, sizeof m));                 /* no mark */
	memcpy(m + 1080, "M.K.", 4); m[950] = 1;
	for (i = 1; i < 32; i++) sample(i, 0, 0, 0, 1);
	sample(1, 512, 40, 0, 1); sample(2, 512, 64, 100, 300);
	assert(!mod_init(m, sizeof m - 1) && mod_init(m, sizeof m));    /* cut short, whole */
	cell(0, 0, 0, 0, 0xF, 1);                       /* one tick a row, then three: the film's silence */
	cell(2, 0, 0, 0, 0xF, 3);
	cell(2, 1, 1, 180, 0, 0); cell(2, 2, 2, 219, 9, 2); cell(2, 3, 2, 302, 0xC, 20);
	cell(3, 1, 0, 0, 0xA, 0x0F); cell(3, 2, 0, 0, 0xA, 0x20); cell(3, 3, 0, 0, 0xA, 0x02);
	cell(4, 1, 0, 0, 0xA, 0x0F); cell(4, 2, 0, 0, 1, 4); cell(4, 3, 0, 0, 2, 5);
	cell(5, 1, 1, 180, 9, 5);                       /* beyond the end: from the start */
	assert(mod_init(m, sizeof m));
	ticks(3);                                       /* rows 0 and 1, and row 2 begins */
	assert(mod_ch[1].trig && mod_ch[1].ptr == s1 && mod_ch[1].len == 512 && mod_ch[1].per == 180 && mod_ch[1].vol == 40 && mod_ch[1].llen < 2);
	assert(mod_ch[2].trig && mod_ch[2].ptr == s2 + 512 && mod_ch[2].len == 400 - 256 && mod_ch[2].lptr == s2 + 200 && mod_ch[2].llen == 300);
	assert(mod_ch[3].vol == 20 && mod_ch[3].len == 400);
	ticks(1); assert(!mod_ch[1].trig);
	ticks(2); assert(mod_ch[1].vol == 40);          /* row 3: a slide begins with its second tick */
	ticks(2); assert(mod_ch[1].vol == 10 && mod_ch[2].vol == 64 && mod_ch[3].vol == 16);
	ticks(3); assert(mod_ch[1].vol == 0 && mod_ch[2].per == 211 && mod_ch[3].per == 312);
	ticks(1); assert(mod_ch[1].trig && mod_ch[1].ptr == s1 && mod_ch[1].len == 512 && mod_ch[1].vol == 40);
	ticks(2 + 58 * 3); assert(mod_ch[1].vol == 40);
	ticks(1); for (i = 0; i < 4; i++) assert(mod_ch[i].vol == 0 && !mod_ch[i].trig);     /* the end */
	puts("player: ok");
	return 0;
}
