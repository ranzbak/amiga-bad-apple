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

Only whole pairs of pixels are written: what is left out begins and ends on an even pixel. So there is always just one state between two spans, a pair whose first pixel is known or none, and the code is there once for each.

What is not known is drawn: at the start, and rows that somebody else drew in (`cpu_forget()`, the digits of F1). Pictures may come in any order, for it does not matter which one the buffer had.

## What a picture costs
FIGURES

## For Garden
Garden's E04 needs the same at 640x360. Take from `src/cpu.c`: `Flat` with its macros, `pixel[]` and `draw_row()`; from `src/film.h`: `Span` and its three functions. `draw_row(to, s, last, was)` draws one row from its spans, which have to be `W` pixels together, `W` even; `to` on a multiple of 4. `was` is `KEPT` longs for each row of each buffer, on a multiple of 64; `NONE` in the first: nothing is known.
- Garden's `lines_draw()` gives a row in columns of 64 pixels, as points, and only the columns that differ from the row before. So its `to()` has to turn points into spans, keep the spans of a whole row, and call `draw_row()` when the next row begins; for a row like the one before it the same spans go in again.
- A span's grey is 8.8 bits, of which nine go into the span, and a ramp is at most 127 pixels. Garden's points have greys of `255 * 256`: the same unit.
- Greys are 3 to 253, as for the engine (`BLACK`, `WHITE`), or the cut to 5 and 6 bits is no rounding.
- Bitmaps and falling texts are no spans: rows with them are written as they are, and `cpu_forget()` for those rows.
- The three buffers: whoever flips passes the number of the buffer.
