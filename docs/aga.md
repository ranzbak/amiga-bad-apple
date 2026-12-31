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
   Two different cells with the same hash of 31 bits would leave 32 pixels of an old picture until the next change there; it would be seen by chance only.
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

SPEED

## The screen and the way back
From Garden, and that from Masagin. The OS opens a screen of 320x256 in five planes with the palette and three buffers; the program copies its copper list once for each buffer with that buffer's planes, and takes the machine over: `LoadView(NULL)`, `OwnBlitter()`, `Forbid()`, own interrupts of level 2 (keys) and 6 (CIA-B: the sound's timer, and the mouse button).
A buffer is shown from the next vertical blank on (COP1LC), and the one that is drawn next is never the one that is seen or waits to be seen. At the end everything goes back.

- An NTSC machine gets the PAL screen, if its monitor is there: 240 lines do not fit on 200.
- **By itself:** without Picasso96, without a mode that fits, or without the 3D engine the program takes AGA, as Garden does.
- The sound is the film's track by Paula, as with `PAULA`. The module needs all four channels; here is nothing in its way.

## Memory
Counted: 17 MB of fast RAM (the film 6.4, the sound 9.7, tables and lists) and 0.18 MB of chip RAM (three screens of 51 KB, the sound's rings of 17 KB, three copper lists); the program asks for 200 KB of chip RAM before it begins.
