Done 2026-12-31: board run on i4a, docs/board.md; Paul: sound and images perfect

# B01 The film as lines of grey

**Goal:** a converter on the PC that turns the film into one data file, and the player's code (C, runs on PC and 68k) that unpacks a picture into rows of points. docs/design.md, "The picture".

**Acceptance**
- Both ways of design.md measured on the same sample of pictures (the hardest ones among them: 63 s, the double images near 114 and 150 s, the glows near 96 s, the petals): bytes, points, error. The choice and its figures in docs/data.md.
- The data for all 219.5 s: 12 MB at most. The format is in docs/data.md.
- Each picture compared with the film at 640x480: mean difference and the share of pixels off by more than 48 of 255, by part of the film; worst pictures with reasons. Mean under 1.5 of 255, no picture where something is missing that the eye sees.
- A side by side film with sound, original left, ours right: `~/.cache/badapple/side.mp4`.
- `FROM` any second within 0.1 s of work on the board (calculated).
- A test with sanitizers over pictures of all parts, and one that a broken file does not crash the player.

## Interface stands
2026-12-31. `src/film.h` (rows of spans for whoever draws them; `src/film_half.c`: the same at 320x240), `src/engine.h` (open, picture, run) and the format of docs/data.md do not change any more, unless a fault turns up. The figures in both documents and the data file itself still do.
**For B03:** `engine_picture()` already draws a crowded picture's upper rows, so the buffer has to be free before it, not only before `engine_run()`.

## Notes
2026-12-31 (figures and method: docs/data.md)
- Rows of points against outlines on 19 hard pictures (bytes estimated from entropy, error measured): 21.9 MB and a mean of 1.46 against 9.1 MB and 0.90. Outlines.
- The data: 6,391,600 bytes for 10,973 pictures, 50 a second, each on its own. Mean difference 0.47, 0.027 % of the pixels off by more than 48 (measured, all pictures). Five single pictures have a mean over 3; the worst is a smear with 4.99.
- The converter makes a picture coarser until the Amiga can do it: 1171 of them.
- After the first look at the Amiga program: errors in the dark count more (the rim of the moon's glow was a coarse polygon) and lone sparks, too (the stars around the broom were gone). Flat greys were neutral in RGB565 already; ramps are not.
- `FROM`: one picture and the tables, 0.05 s at most (calculated).
- Not judged: whether leaving out every sixth picture is seen. It has to be looked at on the board (docs/engine.md, "50 of 60").
