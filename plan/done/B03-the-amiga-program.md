Done 2026-12-31: board run on i4a, docs/board.md; Paul: sound and images perfect

# B03 The program for the Amiga, RTG

**Goal:** `BadApple`, from Garden's `src/amiga.c`: P96 640x480 at 16 bits, three buffers, 50 pictures a second at most, the picture follows the sound. Needs B02's interface; may begin when that stands.

**Acceptance**
- Arguments of docs/design.md, keys, icon, `STATS` with the film's parts (pictures a second, slowest picture and where, counts over 1/25 and 1/50 s), `HELP`.
- The whole film in FS-UAE with sound, and the OS well afterwards.
- A start text with whose work it is and that they are not involved; a warning for flashing pictures if the film has them.
- Package in `build/badapple.zip`, never published.

**Notes**
- 2026-12-31: `src/amiga.c` stands, from Garden e242b08. Taken out of it, to come back with B07: `aga`, `own` (the OS off) and `cia_clock()` as the only clock then, `sys_off()` / `sys_on()` with the stubs for levels 2 and 6, `list_open()`, `show()`, `digits_aga()`, `key()` and `mouse()`, the loading of a second data file. Gone for good: the textures, `seen.dat`, `STROBE`, `big()` in pieces.
- `NOHONIG`, `AGA` and `MODULE` are not offered yet. B06 starts at the three lines in `run()` that look for the engine and at `engine_picture()` / `engine_run()`; B05 beside `ahi_open()` and `paula_start()`: it needs all four channels, the ring takes two.
- Flashes, counted on the PC over the whole film (32x24 cells, 60 a second): the whole picture's luminance changes by a tenth or more there and back at most twice in a second (118.7 s), by a fifth 63 times in all, once each way. The usual limit is three a second, so there is a line of warning, no option.
- The parts of STATS are chosen by a sheet of the film with a picture for each second.
- 2026-12-31, FS-UAE (031b2bd, data of 23c248a): the whole film with sound through the Toccata, 10714 pictures, to the end; the memory is all there afterwards (three runs, `Avail FLUSH` the same after each). 558 screen pictures of it, one in two seconds: each is the film's own of that second within 4 of 255 on average (32x24 cells). Seen beside the film: the stars around the broom (18 to 25 s) are missing and the glow of the moon has steps: both are the converter's.
- Messages seen: no `badapple.dat`, a wrong one, no `badapple.snd`, 16 MB of memory, no Picasso96, no FPU, FROM too large. With 32 MB Paula plays by itself.
- Its speeds mean nothing. Memory (added up): 46 MB with AHI, 17 MB with Paula, beside three pictures of 0.6 MB on the card.
- Since 1e022a0 a crowded picture is drawn in parts, so for those "lists" in STATS has most of the engine's time in it, too.
- Started as Workbench does it (a WBStartup message, no shell; by a small program of the test, not by a click): text in a window of its own, the film, Esc; and with a file missing the message in a requester.
- The whole film once more with 1e022a0 and its data (6,682,986 bytes): 10802 pictures, to the end, the memory all there afterwards. All arguments, Esc and the messages were seen; F1 and F10 by a build that takes them from other keys, since the emulator's script does not pass on function keys.
- Not tried: a real click on the icon, the mouse button, Ctrl-C, the raster of the card, a real Toccata; and nothing is known of the speed. Those are B08's, with `BadApple STATS`.
