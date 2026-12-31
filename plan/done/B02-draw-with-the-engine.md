Done 2026-12-31: board run on i4a, docs/board.md; Paul: sound and images perfect

# B02 The Honig 3D engine draws it

**Goal:** the rows of B01 as runs of the engine, straight into a buffer on the card. Needs B01's code that unpacks.

**Acceptance**
- The film drawn with the PC model of the engine; compared as in B01.
- 68k code = PC pictures to the pixel, for a sample over all parts.
- Clocks: the engine's calculated for all pictures, the CPU's simulated for the dearest and a sample, fitted for the rest. With CPU x 1.22: 95 % of the pictures within 1/50 s, none over 1/25 s. If a picture is over: what it is, and what would help.
- Nothing is written to memory while the engine works, but its registers. Only what Maggie 3D has.

## Interface stands
2026-12-31. `src/film.h` (rows of spans for whoever draws them; `src/film_half.c`: the same at 320x240), `src/engine.h` (open, picture, run) and the format of docs/data.md do not change any more, unless a fault turns up. The figures in both documents and the data file itself still do.
**For B03:** `engine_picture()` already draws a crowded picture's upper rows, so the buffer has to be free before it, not only before `engine_run()`.

## Notes
2026-12-31 (figures and method: docs/engine.md)
- 68k code = PC to the pixel in 114 pictures over all parts, nothing stored while the engine works (emulator).
- CPU x 1.22 + engine: 96.0 % within 1/50 s, the worst 4.28 M clocks of 4.54 M (engine calculated, CPU simulated for the dearest and a sample, fitted for the rest). Not measured on the board.
- CPU alone, simulated: 96.2 % within 1.5 M clocks, at most 2.71 M.
- What made it fast enough: outlines instead of lines in memory, so that all stays in the cache (the tree 4.36 to 3.03 M), and drawing in parts of 4096 spans.
