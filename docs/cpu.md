# The way without the engine: the CPU draws

`NOHONIG`, or by itself where there is no 3D engine. `cpu_picture(time, at, pitch, buffer)` in `src/cpu.c` works the picture out as for the engine (docs/engine.md, "From outlines to spans") and writes the spans to the card, but only what changed since the last picture in **this** buffer.
The pixels are the engine's, all of them: the CPU rounds as the engine does, in ramps too.

## What costs
The card's memory is the limit. A store there takes 12.3 clocks on the board, for one pixel as for two; the core writes longs and nothing wider, so 64-bit stores and MOVE16 bring nothing (Mesh and Ink tried: Masagin, `docs/notes`). All of a picture is 153,600 stores, 1.9 M clocks. Memory that is not in the cache is no refuge: 139 clocks to read 64 bytes, some 230 to write them.
- To compare pixels with a shadow in memory would take 4 clocks a pixel for reading it alone, 1.3 M for a picture. To write a pixel takes 6.
- To keep all spans of each buffer and compare those was built first. In a crowded picture they are 80 KB, and for spans of a few pixels the comparing took longer than the store that it saves.
- So only **long pieces of one grey** are kept, 32 pixels or more: that is where nearly all of the pixels are that stay as they are. One is a long, a row has 15 of them at most, 64 bytes, and all that is known of a buffer is 30 KB.

## A row
1. Spans that are not long, and all ramps, are written.
2. A long piece of one grey is looked for among those that the row shows now. Where both have the same grey as the card shows it (its upper six bits), 4 pixels or more, nothing is written. The rest is.
3. The row's long pieces replace the old ones.

Only whole pairs of pixels are written: what is left out begins and ends on an even pixel. So between two spans either a pair is complete or its first pixel waits for the second one, and the code is there once for each.

What the 68080 wants (simulated):
- **Nothing on the stack while a row is drawn.** A store to memory waits behind all that is still on its way to the card, and a read of it waits, too. The compiler had one variable there, across two lines of the cache at that: 0.6 M clocks for the tree. So what only long pieces need is in a function of its own, `leave_out()`.
- An address that is only just worked out is waited for. So a ramp looks up its next two pixels before it writes these two: 20 clocks for a pair, 28 before. Two greys in one register without a table took 24.

What is not known is drawn: at the start, and rows that somebody else drew in (`cpu_forget()`, the digits of F1). Pictures may come in any order, for it does not matter which one the buffer had.

## What a picture costs
Counted, simulated and estimated, 2026-12-31, not measured on the board. `make costs-cpu` makes the table: the counts are exact for every picture (`build/play ... cpu`), 54 pictures were simulated with the board's memory (`CPU=1 tools/bench/bench.sh`, 12.06 clocks for a store to the card), and the clocks of the others are a sum over the counts that suits those 54 (1 % off in the middle, 8 % at most). All of it times 1.22, as Garden and Masagin were slower on the board than simulated.
Millions of clocks on the board; 1/50 s is 2.27, 1/25 s is 4.54. The clocks and the last column are for a show of 25 pictures a second, 1/50 s for one of 50: the fewer pictures, the more changes from one to the next.

| part | seconds | half of them under | 95 % under | dearest | at | % in 1/50 s | % in 1/25 s |
|---|---|---|---|---|---|---|---|
| girl with the bow, apple | 0.0-11.0 | 1.41 | 2.00 | 2.69 | 0.0 | 99.1 | 100.0 |
| witch on a broom | 11.0-26.0 | 1.30 | 3.42 | 5.34 | 15.9 | 84.3 | 97.6 |
| bottle, girl with the book | 26.0-36.0 | 1.17 | 1.91 | 3.89 | 27.3 | 99.0 | 100.0 |
| girl with wings, cup | 36.0-41.0 | 1.72 | 2.55 | 3.28 | 40.6 | 93.6 | 100.0 |
| knives | 41.0-49.0 | 1.38 | 2.91 | 3.44 | 49.0 | 85.0 | 100.0 |
| girl with crystal wings | 49.0-57.0 | 3.05 | 5.86 | 7.43 | 56.1 | 12.2 | 88.0 |
| swords | 57.0-62.5 | 2.59 | 4.12 | 4.39 | 57.0 | 25.5 | 100.0 |
| the tree | 62.5-64.0 | 4.93 | 6.47 | 6.78 | 62.8 | 17.3 | 39.5 |
| girl with a fan, boat | 64.0-72.0 | 1.36 | 1.64 | 1.74 | 65.8 | 100.0 | 100.0 |
| scythe | 72.0-78.0 | 1.80 | 3.27 | 3.48 | 75.0 | 77.0 | 100.0 |
| half black, half white | 78.0-84.0 | 1.44 | 3.88 | 5.36 | 83.4 | 80.3 | 96.7 |
| flames | 84.0-90.5 | 1.44 | 2.93 | 3.32 | 90.4 | 86.2 | 100.0 |
| white, two girls | 90.5-97.0 | 2.61 | 5.17 | 5.44 | 91.0 | 41.5 | 90.2 |
| moon with a glow | 97.0-111.0 | 2.78 | 6.40 | 7.92 | 98.2 | 22.4 | 80.0 |
| three players, double images | 111.0-120.0 | 2.94 | 4.94 | 5.48 | 115.6 | 34.4 | 89.8 |
| ears of a rabbit | 120.0-125.5 | 2.12 | 3.72 | 4.37 | 122.3 | 65.5 | 100.0 |
| leaves, girl with a staff | 125.5-133.0 | 1.91 | 3.21 | 3.72 | 127.4 | 69.9 | 100.0 |
| girl with a hat, the eye | 133.0-142.0 | 1.37 | 2.79 | 4.56 | 139.4 | 92.7 | 99.6 |
| umbrella, ribbons | 142.0-149.0 | 1.54 | 3.51 | 4.06 | 146.4 | 81.7 | 100.0 |
| horns, double images | 149.0-156.0 | 1.67 | 3.93 | 4.47 | 152.4 | 76.0 | 100.0 |
| writer, wings | 156.0-161.0 | 1.79 | 3.49 | 3.71 | 156.0 | 72.4 | 100.0 |
| horns and chain | 161.0-167.5 | 2.01 | 2.44 | 2.89 | 167.4 | 90.8 | 100.0 |
| doll | 167.5-180.0 | 1.47 | 2.43 | 3.04 | 178.0 | 93.3 | 100.0 |
| sparks | 180.0-181.5 | 2.88 | 3.60 | 3.64 | 181.3 | 30.7 | 100.0 |
| petals, parasol | 181.5-189.0 | 2.21 | 3.24 | 3.58 | 181.5 | 59.2 | 100.0 |
| scythe again | 189.0-196.0 | 1.58 | 2.67 | 3.01 | 190.1 | 83.7 | 100.0 |
| dots, dancer | 196.0-203.0 | 0.86 | 2.61 | 3.31 | 198.2 | 92.0 | 100.0 |
| black and white fields | 203.0-209.0 | 1.53 | 2.38 | 3.02 | 203.6 | 96.3 | 100.0 |
| yin and yang, apple | 209.0-217.0 | 2.62 | 4.15 | 4.41 | 210.5 | 43.2 | 100.0 |
| end | 217.0-219.5 | 0.39 | 1.83 | 4.29 | 217.0 | 96.7 | 100.0 |
| whole film | 0.0-219.5 | 1.70 | 3.94 | 7.92 | 98.2 | 71.9 | 96.9 |

**The film has 25 pictures a second and more, but for 6.8 s in all** (171 of 5,487 pictures): the tree (62.7-63.6 s), the moon's glow (97.2-98.8 s), the wings (50.3-50.8 s), the players at 110 and 115 s and some shorter ones. The dearest, at 98.2 s, takes 7.9 M clocks, 14 pictures a second. The film keeps its time, for it follows the sound.

What is in the way there is not the card. For the dearest pictures the writes are a tenth to a third of the clocks; working out the spans is about half (2.3 to 2.8 M simulated for 20,000 spans), and finding each span's pixels is the rest.
- AMMX brings nothing: the writes are longs whatever the CPU has, and the rest is one span after the other.
- **Proposed, not built:** fewer or shorter outlines from the converter in just these pictures, for that helps the engine's way too, which works out the same spans.
- Half resolution with every pixel four times (`film_picture_half`) in those pictures only: with the same clocks for each count, 45 of the 171 would still be late, and one sees it. So only if the converter cannot.

## For Garden
Garden's E04 needs the same at 640x360. Take from `src/cpu.c`: `Flat` with its macros, `pixel[]`, `r`, `leave_out()` and `draw_row()`; from `src/film.h`: `Span` and its three functions. `draw_row(p, s, last, was)` draws one row from its spans, which have to be `W` pixels together, `W` even; `p` on a multiple of 4. `was` is `KEPT` longs for each row of each buffer, on a multiple of 64; `NONE` in the first: nothing is known.
- Garden's `lines_draw()` gives a row in columns of 64 pixels, as points, and only the columns that differ from the row before. So its `to()` has to turn points into spans, keep the spans of a whole row, and call `draw_row()` when the next row begins; for a row like the one before it the same spans go in again.
- A span's grey is 8.8 bits, of which nine go into the span, and a ramp is at most 127 pixels. Garden's points have greys of `255 * 256`: the same unit.
- Greys are 3 to 253, as for the engine (`BLACK`, `WHITE`), or the cut to 5 and 6 bits is no rounding.
- Bitmaps and falling texts are no spans: rows with them are written as they are, and `cpu_forget()` for those rows.
- The three buffers: whoever flips passes the number of the buffer.
