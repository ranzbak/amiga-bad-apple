# The film on AGA, drawn by the CPU

`BadApple AGA`: 320x240 in 32 greys on a PAL screen of 320x256, at most 50 pictures a second, the OS switched off. No graphics card, no 3D engine, no blitter and no AMMX is needed. After Garden's (e242b08, its docs/aga.md).

| file | what |
|---|---|
| `src/aga.c` | `aga_picture(number, buffer)`: a picture of the file into the bitplanes of a buffer |
| `src/takeover.h` | the OS off and back, the copper lists, the three buffers; part of `src/amiga.c` |
| `src/c2p.h` | 32 pixels to planes, from Garden |
| `tools/playaga.c`, `planes.py`, `agacheck.py`, `bench/aga.c` | the same on the PC, how many planes, the 68k against the PC, the clocks |

## From outlines to bitplanes
1. `src/film_half.c` gives the picture as rows of spans at 320x240, with its own softness and rows: nothing is worked out at 640x480 and halved.
2. **A cell is 32 pixels of a row, one long in each plane.** A cell that lies in a span of one colour is done as it is. The others become 32 bytes first and then planes.
3. **Only what the buffer does not show yet goes to chip RAM.** For each cell a buffer knows a number: its colour, or a hash of its longs. That is 9.6 KB a buffer and stays in the CPU's cache. Of a cell of one colour over another only the planes are written that differ.
   Two different cells with the same hash would leave 32 pixels of an old picture until the next change there. By chance that is once in thousands of films. With Garden's hash it was not by chance: edges change a few pixels in two planes at once, and one product for each long let those cancel each other, in 462 of
   16,460 pictures (counted: the film in order, and every second picture). Now there are two products and no such picture, shown in any step from every picture to every sixteenth. Garden's `hash()` still has the fault; how often it shows there was not counted.
4. A picture that comes late is left out. The next one is compared with what its buffer really has, so it does not matter which ones were left out.

What was tried for step 2, picture 2523 (a smear, 1425 cells of more than one colour), all of the picture, simulated: every place where the colour changes inverts the rest of its cell in five planes, 3.49 M clocks; the same on eight pixels at a time in one long, 3.74 M; that in two steps, 3.44 M; bytes and then planes, 2.98 M. So it is the bytes. Then the cells and the loop for the ramps were made quicker by looking at where the clocks go.

## Planes
Counted and measured on all 10,973 pictures (`make planes`): the difference to the film made as small, and KB to chip RAM a picture at 50 a second with three buffers. The greys of each palette are those that make the squared error least, an error in the dark counting more; black and white are always there.

| planes | mean difference, of 255 | worst picture | off by more than 48 | KB a picture: mean / 95 % are below / most |
|---|---|---|---|---|
| 1 | 3.16 | 99.9 | 2.87 % | 2.0 / 3.9 / 9.4 |
| 2 | 1.27 | 32.2 | 0.36 % | 4.7 / 9.1 / 18.1 |
| 3 | 0.71 | 20.7 | 0.018 % | 7.6 / 14.3 / 25.1 |
| 4 | 0.52 | 9.7 | 0.010 % | 10.4 / 19.5 / 33.8 |
| **5** | **0.46** | **6.5** | **0.008 %** | **13.2 / 24.5 / 41.1** |

**Five.** Three do for most of the film: one or two pixels of grey at an edge need no more. But the moon's glow stands still for twelve seconds (99 to 111 s), and with 16 greys its steps are seen as lines, with 32 hardly (looked at, twice as large). The file has 32 greys itself, so a sixth plane can bring little.
The fifth plane costs 2.8 KB a picture, about 0.07 M clocks, and it does not decide which pictures take too long: there the CPU's part is four times the way to chip RAM.

The palette is the same for the whole film and stands in the copper lists; nothing is written there while the film runs. Colour 0 is black, for the borders show it; 31 is white.

## What a picture costs
Millions of clocks at 113.44 MHz: 2.27 are 1/50 s, 4.54 are 1/25 s. 2026-12-31, `make costs`, which has the whole table by part.

| | 50 % | 95 % | worst | |
|---|---|---|---|---|
| CPU, simulated | 0.87 | 1.70 | 3.25 | |
| to chip RAM | 0.35 | 0.68 | 1.15 | |
| CPU x 1.22, and that | 1.42 | 2.72 | 4.85 | picture 5515, at 110.3 s |

- **Simulated:** the CPU's clocks of the 18 pictures in `tools/bench/clocks_aga.txt`, the dearest among them, on the AP68080 in RTL with the board's memory. Each buffer has what it has in the film.
- **Fitted:** those of the others, a sum over what is counted in them: 561 clocks for a cell of more than one colour, 398 for a line of an outline, 145 for a span, 21 for a ramp in a row, 9 for its pixel. That is 1 % off for the simulated ones in the middle and 4 % at most.
- **Counted:** the longs to chip RAM, for a show of 25 pictures a second (for 1/50 s: of 50). 96 clocks each: 4.7 MB/s, the lower end of what the board gives while a screen is shown. Masagin's screen of eight planes had 77 on the board. That the CPU works on while a long is under way is not counted.
- CPU x 1.22 is what Masagin and Garden took on the board. **An estimate for the board; nothing here has been measured on it.**

**Within 1/50 s: 85 % of the pictures. Within 1/25 s: all but 19 of the 10,973**, and those by 7 % at most: 2 at 56.1 s, 6 at 63 s, 11 at 110.3 s. With 77 clocks for a long it is 88.5 % and all but 4. The hash that edges do not fool took 3 % of it: with the old one there were 5. A buffer is shown at a vertical blank only, so a picture that takes longer than 1/50 s is seen for two frames.

| part | over 1/50 s | worst | why |
|---|---|---|---|
| the tree, 62.5 to 64 s | 76 % | 4.62 | 1500 corners of twigs |
| girl with the crystal wings, 49 to 57 s | 72 % | 4.81 | double images in smears: over 20 ramps in a row |
| three players; swords; two girls; yin and yang | 36 to 47 % | 4.28 | smears |
| the moon, 97 to 111 s | 30 % | 4.85 | the glow, and the hands before it in double images |
| all others | 19 % at most, most of them under 12 | 3.99 | |

Of the dearest pictures' clocks a half goes into the outlines' rows (`src/film.c`), a third into bytes and planes, a fifth to chip RAM. So what would help, if the board asks for it, in this order: a limit for AGA's clocks in the converter, as there is one for the 3D engine (`MOST` in `tools/vector.c`: it makes the few dear pictures coarser and costs nothing here);
four planes (0.06 to 0.1 M a picture less); the row loop of `src/film.c` in assembler. The blitter has little to take over: what goes to chip RAM is the smallest part, and it is soft edges, not areas.

## How it is checked
- `tools/agacheck.py`: the 68k's code in the emulator Unicorn, with three buffers in turn, gets pictures from all over the film out of order, with some left out, and its planes are the same to the bit as those that the PC draws into a black buffer: 84 pictures in `make test`, 891 in `make check`. Both also draw the whole film in order on the PC, every picture and every second one, in three buffers and in a black one: the same to the bit.
- `tools/playaga.c` with sanitizers, 700 pictures over the whole film in `make test`; and by hand 3600 pictures out of 12 broken files: no access outside its memory.
- `make planes` compares every picture with the film made as small: the table above.
- `make film-aga`: the film on the left, AGA on the right, with the sound.
- **FS-UAE, the whole film** (2026-12-31, in two runs, for the first ended at its time limit at 153 s; the second went from 150 s to the end): a picture of the screen each second beside the film's: no broken one; 49.9 pictures a second there, which says nothing about the board. F1, F10, Esc, `TIME`, no graphics card (AGA by itself), no AGA and too little chip RAM (messages, return code 10) all work;
  the OS is back each time, the RTG version runs after it, and `Avail FLUSH` shows the same free memory after a second run. Not tried: Ctrl-C, the mouse button, which the script cannot press, and the icon.

## The screen and the way back
From Garden, and that from Masagin. The OS opens a screen of 320x256 in five planes with the palette and three buffers; the program copies its copper list once for each buffer with that buffer's planes, and takes the machine over: `LoadView(NULL)`, `OwnBlitter()`, `Forbid()`, own interrupts of level 2 (keys) and 6 (CIA-B: the sound's timer, and the mouse button).
A buffer is shown from the next vertical blank on (COP1LC), and the one that is drawn next is never the one that is seen or waits to be seen. At the end everything goes back.

- An NTSC machine gets the PAL screen, if its monitor is there: 240 lines do not fit on 200.
- **By itself:** without Picasso96, or without a mode that fits, the program takes AGA. With a card but without the 3D engine the CPU draws on the card (docs/cpu.md).
- The sound is the film's track by Paula, as with `PAULA`. The module needs all four channels; here is nothing in its way.

## Memory
Counted: 17 MB of fast RAM (the film 6.4, the sound 9.7, tables and lists) and 0.18 MB of chip RAM (three screens of 51 KB, the sound's rings of 17 KB, three copper lists); the program asks for 200 KB of chip RAM before it begins.
