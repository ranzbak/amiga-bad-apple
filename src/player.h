/* the ProTracker effects badapple.mod uses: 9 A C F (1 and 2 also work); at the end silence.
   Taken from Gravity (../demo-intrinic, branch newmusic, d1921c1). */
typedef struct {
	const signed char *ptr, *lptr;  /* the note, then its loop */
	unsigned short len, llen;       /* in words, as Paula wants them */
	unsigned short per;
	unsigned char vol, trig;        /* trig: start ptr/len in this tick */
	unsigned char ins;
} Chan;
extern Chan mod_ch[4];
enum { MOD_TEMPO = 138 };               /* ticks of 2.5 s / 138, all the way: the timer is set once */
int  mod_init(const unsigned char *mod, unsigned long size); /* 0: not a module we can play */
void mod_tick(void);
