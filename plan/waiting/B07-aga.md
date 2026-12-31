Waits for: the board (B08). If the 19 pictures at 56, 63 and 110 s are late there: a clock limit for AGA in the converter

# B07 AGA

**Goal:** 320x240 on a PAL screen, OS off, three buffers, Paula with the module. Last (Paul). From Garden's `src/aga.c` and its screen. How many planes: counted, as there (error against KB to chip RAM). Whether the blitter helps: `BlitTest` on the board (Garden's E06).

**Acceptance:** as Garden's E06: all pictures compared, clocks simulated, whole film in FS-UAE, 25 pictures a second or more expected on the board.

## 2026-12-31
- `src/aga.c` and `src/takeover.h`, from Garden e242b08. 320x240 in **32 greys, five planes**, counted over all 10,973 pictures: with four the moon's glow shows lines for twelve seconds; the fifth costs 2.8 KB a picture. Table, and why: docs/aga.md; sheet: `~/.cache/badapple/aga/planes.png`.
- `AGA`: OS off and back, three buffers, the film's track by Paula, FROM, TIME, STATS, F1, Esc, F10, Ctrl-C, mouse button. By itself without Picasso96 or its mode; with a card but no engine it is B06's way. `MODULE` is not built; Paula's other two channels and the timer are free for it.
- **The 68k's planes are the PC's to the bit:** 891 pictures from all over the film (jumps, left out ones, three buffers), and the whole film in order on the PC against a black buffer. In `make test` 84 of them; `make test` took 37 s. Sanitizers clean, broken files too.
- **That test found a fault that Garden has, too:** its `hash()` lets edges cancel between two planes. Here a cell stayed wrong in 462 of 16,460 pictures. Two products for each long cure it (3 % of the clocks). Not mended in Garden.
- **Speed, simulated and fitted, CPU x 1.22, 96 clocks a long to chip RAM:** half of the pictures under 1.42 M clocks, 95 % under 2.72 M, the worst 4.85 M (5515, 110.3 s). 85 % within 1/50 s, all but 19 pictures within 1/25 s, those by 7 % at most. A limit for AGA's clocks in the converter would settle them: proposed, not built. The blitter has little to take over (chip RAM is a fifth), so `BlitTest` is not needed for this.
- **Emulator:** the whole film in two runs (0 to 153 s, 150 s to the end), a picture of the screen each second beside the film's, none broken; F1, F10, Esc; messages for no AGA and too little chip RAM; no card; free memory the same after a second run; the RTG version runs in between.
- After merging main (B06): AGA, `NOHONIG`, the engine and "no card" once more, 5 s each.
- Not checked: the board (no clocks, no sound, no takeover there), Ctrl-C, the mouse button, the icon, an NTSC machine.
