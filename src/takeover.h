/* AGA for src/amiga.c, which includes this once: the system taken over and given back, and the three buffers on the screen. From Garden's src/amiga.c (e242b08), which has it from Masagin (6a1117f).
   The usual OS-friendly takeover: the screen opened as with RTG, then LoadView(NULL), OwnBlitter, Forbid, all interrupts off and our own level 2 (keyboard) and 6 (CIA-B: music, clock) handlers; a copper list for
   each buffer, copied from the screen's own list (so the same display window, fetch, FMODE and colours) with that buffer's planes. A buffer shows from the next vertical blank by COP1LC. sys_on() puts all of it back. */
enum { AGA_CHIP = 200 << 10 };                  /* bytes for three screens, the sound and the copper lists, and some that the OS takes for a screen */
static Buffer buffer[3];
static UWORD *cl[3];                            /* chip: the copper lists */
static ULONG clsize;
static ULONG *vec, old2, old6;
static UWORD s_intena, s_dmacon, s_adkcon, s_intreq;
static struct View *oldview;
static struct Library *ciaares;
static volatile UBYTE lostA, lostB;             /* CIA flags the OS gets back */

static void key(void)                           /* a key from CIA-A's serial port, then the handshake */
{
	static UBYTE ctrl;
	UBYTE k = ~ciaa->ciasdr, l;
	int n;
	ciaa->ciacra |= CIACRAF_SPMODE;
	k = k >> 1 | k << 7;                    /* the code, bit 7: up */
	for (l = custom->vhposr >> 8, n = 0; n < 3; )   /* 3 lines, 190 us: over the 85 the keyboard needs */
		if ((UBYTE)(custom->vhposr >> 8) != l) { l = custom->vhposr >> 8; n++; }
	ciaa->ciacra &= ~CIACRAF_SPMODE;
	if ((k & 0x7f) == 0x63) ctrl = !(k & 0x80);
	if (k == 0x59 || k == 0x45 || k == 0x33 && ctrl) quit = 1; else if (k == 0x50) fps_on ^= 1;
}
static void mouse(void)                         /* a mouse button pressed, not one held from the start */
{
	static int held = -1;
	const int m = !(ciaa->ciapra & CIAF_GAMEPORT0) || !(custom->potinp & 0x400);
	if (m && !held) quit = 1;
	held = m;
}
static __attribute__((used)) int lev2(void)     /* 1: not the CIA, the OS's servers take it (an expansion on INT2) */
{
	const UBYTE icr = ciaa->ciaicr;
	if (!(icr & 0x1f)) return 1;
	if (icr & CIAICRF_SP) key();
	lostA |= icr & 0x17;
	custom->intreq = INTF_PORTS; custom->intreq = INTF_PORTS;
	return 0;
}
static __attribute__((used)) int lev6(void)
{
	const UBYTE icr = ciab->ciaicr, m = timer >= 0 ? 1 << timer : 0;
	if (!(icr & 0x1f)) return 1;
	if (icr & m) irq();
	mouse();                                /* 50 times a second */
	lostB |= icr & 0x1f & ~m;
	custom->intreq = INTF_EXTER; custom->intreq = INTF_EXTER;
	return 0;
}
/* the handlers' entries: C for the work, the OS's vector when it is not ours; VBR by Supervisor() */
extern UBYTE l2stub[], l6stub[], getvbr[];
static __attribute__((used, noinline)) void stubs(void)
{
	__asm__ volatile(
		"bra.w 9f\n"
		".globl l2stub\nl2stub: movem.l %%d0-%%d1/%%a0-%%a1,-(%%sp)\n jsr %c0\n tst.l %%d0\n movem.l (%%sp)+,%%d0-%%d1/%%a0-%%a1\n"
		" bne.s 1f\n rte\n1: move.l %2,-(%%sp)\n rts\n"
		".globl l6stub\nl6stub: movem.l %%d0-%%d1/%%a0-%%a1,-(%%sp)\n jsr %c1\n tst.l %%d0\n movem.l (%%sp)+,%%d0-%%d1/%%a0-%%a1\n"
		" bne.s 2f\n rte\n2: move.l %3,-(%%sp)\n rts\n"
		".globl getvbr\ngetvbr: movec %%vbr,%%d0\n rte\n"
		"9:\n" : : "i"(lev2), "i"(lev6), "m"(old2), "m"(old6));
}
static int sys_off(void)                        /* 0: not taken over (an interlaced view, other buffer layouts, no chip RAM) */
{
	struct cprlist *c;
	UWORD *s;
	int i, n, b, k;
	oldview = GfxBase->ActiView;
	if (!oldview || !(c = oldview->LOFCprList) || oldview->SHFCprList) return 0;
	s = c->start; n = c->MaxCount;
	if (*s & 1 && !(s[1] & 1)) { s += 2; n--; }     /* the wait for the screen's top: ours start at line 0 */
	for (i = 0; i < n && !(s[2 * i] == 0xffff && s[2 * i + 1] == 0xfffe); i++) ;
	if (i == n) return 0;
	clsize = (8 + i + 1) * 4;
	for (b = 0; b < 3; b++) {
		const struct BitMap *const m = sb[b]->sb_BitMap;
		UWORD *d = cl[b] = AllocMem(clsize, MEMF_CHIP);
		if (!d || m->BytesPerRow != sb[0]->sb_BitMap->BytesPerRow || m->Depth != DEPTH) return 0;
		for (k = 0; k < 8; k++) { *d++ = 0x142 + 8 * k; *d++ = 0; }   /* SPRxCTL: no sprite armed, sprite DMA is off */
		for (k = 0; k < i; k++) {
			const UWORD r = s[2 * k]; UWORD v = s[2 * k + 1];
			if (!(r & 1) && r >= 0xe0 && r < 0xe0 + 4 * DEPTH) {    /* BPLxPTH/L: this buffer's planes */
				const ULONG a = (ULONG)m->Planes[(r - 0xe0) >> 2];
				v = r & 2 ? a : a >> 16;
			}
			*d++ = r; *d++ = v;
		}
		*d++ = 0xffff; *d++ = 0xfffe;
	}
	if (!(ciaares = OpenResource((STRPTR)"ciaa.resource"))) return 0;
	CacheClearU();
	lostA = lostB = 0;
	LoadView(NULL); WaitTOF(); WaitTOF();
	OwnBlitter(); WaitBlit();
	Forbid();
	s_intena = custom->intenar; s_dmacon = custom->dmaconr; s_adkcon = custom->adkconr; s_intreq = custom->intreqr;
	vec = SysBase->AttnFlags & AFF_68010 ? (ULONG *)Supervisor((ULONG (*)())getvbr) : 0;
	custom->intena = 0x7fff;
	custom->intreq = 0x7fff; custom->intreq = 0x7fff;
	custom->dmacon = DMAF_ALL & ~DMAF_AUDIO;        /* the sound keeps its channels */
	old2 = vec[0x68 / 4]; old6 = vec[0x78 / 4];
	vec[0x68 / 4] = (ULONG)l2stub; vec[0x78 / 4] = (ULONG)l6stub;
	custom->cop1lc = (ULONG)cl[0]; custom->copjmp1 = 0;
	custom->dmacon = DMAF_SETCLR | DMAF_MASTER | DMAF_RASTER | DMAF_COPPER;
	own = 1;
	custom->intena = INTF_SETCLR | INTF_INTEN | INTF_PORTS | INTF_EXTER;
	return 1;
}
static void sys_on(void)                        /* a no-op unless the OS is off */
{
	if (!own) return;
	custom->intena = 0x7fff;
	own = 0;
	vec[0x68 / 4] = old2; vec[0x78 / 4] = old6;
	custom->cop1lc = (ULONG)GfxBase->copinit;
	custom->dmacon = DMAF_ALL & ~DMAF_AUDIO;
	custom->dmacon = DMAF_SETCLR | (s_dmacon & DMAF_ALL & ~DMAF_AUDIO);
	custom->adkcon = 0x7fff; custom->adkcon = INTF_SETCLR | s_adkcon;
	custom->intreq = 0x7fff; custom->intreq = INTF_SETCLR | s_intreq;
	custom->intena = INTF_SETCLR | s_intena;
	Permit();
	if (lostA) SetICR(ciaares, CIAICRF_SETCLR | lostA);     /* timers and the rest the OS's handlers missed */
	if (lostB) SetICR(ciares, CIAICRF_SETCLR | lostB);
	LoadView(oldview); WaitTOF(); WaitTOF();
	RethinkDisplay();
	DisownBlitter();
}
static const ULONG *aga_palette(void)           /* for SA_Colors32 */
{
	static ULONG p[2 + 3 * (1 << DEPTH)];
	int i;
	p[0] = 1UL << (DEPTH + 16);
	for (i = 0; i < 3 << DEPTH; i++) p[1 + i] = aga_greys[i / 3] * 0x01010101UL;
	return p;
}
static void aga_buffers(int high)               /* all of the screen black, and the picture in its middle */
{
	int b, k;
	for (b = 0; b < 3; b++) {
		struct BitMap *const m = sb[b]->sb_BitMap; const long row = m->BytesPerRow;
		for (k = 0; k < DEPTH; k++) {
			memset(m->Planes[k], 0, high * row);
			buffer[b].plane[k] = (u32 *)(m->Planes[k] + (high - AGA_H) / 2 * row);
		}
		buffer[b].pitch = row / 4;
		aga_buffer(buffer + b);
	}
}
/* The buffer from the next vertical blank on, at most one in a frame. The one that it takes the place of is seen until then, the one before that is free: with three of them nobody draws into what is seen */
static void show(int b)
{
	while (!(custom->intreqr & INTF_VERTB)) ;
	custom->cop1lc = (ULONG)cl[b];
	custom->intreq = INTF_VERTB; custom->intreq = INTF_VERTB;
}
static void digits_aga(Buffer *b)               /* white is the last colour */
{
	int y, x, i;
	for (y = 0; y < 14; y++) {
		u32 bits = 0;
		for (x = 15; x >= 0; x--) bits = bits << 2 | (fps_bits[y / 2] >> x & 1 ? 3 : 0);
		for (i = 0; i < DEPTH; i++) b->plane[i][(y + 2) * b->pitch + AGA_CELLS - 1] = bits;
		b->was[(y + 2) * AGA_CELLS + AGA_CELLS - 1] = AGA_NEW;
	}
}
