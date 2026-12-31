# Design

Paul, 2026-12-31: a new project; the usual arguments, HELP too; options for sound and picture; the Honig 3D engine is the main way to draw, RTG without it the way out, AGA last; use what we learned about small modules that sound good. "50 fps must be doable, lowest frames at 25fps."

## Goal
| | |
|---|---|
| speed on the board | 50 pictures a second (PAL, the most we show), **no picture over 1/25 s** (4.54 M clocks at 113.44 MHz) |
| RTG | 640x480, 16 bits, three buffers, OS alive |
| AGA | 320x240 on a PAL screen, three buffers, OS off and back |
| sound | 16 bits through AHI, or Paula: a module of single instruments; the picture follows the sound's clock |
| arguments | `STATS FROM TIME HELP`, picture `NOHONIG AGA`, sound `PAULA MODULE`; F1 pictures a second, Esc, F10, Ctrl-C, mouse button: end |

Not: a video player, a stock A1200, AMMX as a condition (plain C must do; AMMX only if a figure asks for it).

## The source
`~/Downloads/[HD_60FPS] Bad Apple!! [Shadow Art PV].mp4`: 960x720, 60 pictures a second, 219.5 s, 13,172 pictures; AAC 44.1 kHz stereo. **Measured** 2026-12-30 on a third of it, at 640x480:
- the 60 a second are real (not blends of two neighbours);
- edges a picture: half of them under 1166, 5114 at most (at 63 s, the tree);
- grey areas (glow, smoke, double images) in a fifth of the pictures; the rest is black, white and soft edges;
- 400 to 1700 outline points a picture at three grey steps, up to 5300.

## The picture
What the Honig 3D engine does well: a run of pixels of one texture, with a light that changes evenly along it, for 24 / 45 / 175 / 869 clocks at 8 / 32 / 128 / 640 pixels (Masagin's CardCost, board) and 24 for its registers. A whole black and white picture is about 0.5 M clocks. It can copy, add and multiply, and nothing that Maggie 3D lacks may be used.

**The leading idea: a row is a line of grey.** As in Garden (`src/lines.h`): each row is a few points (x, grey), and between two of them the grey changes evenly. One such piece is one run of the engine. A soft edge is a piece a pixel or two wide, a glow a wide one, a white area one long one.
So black and white, soft edges, glow and smoke are one thing and no picture is a special case. Rows that are the same as the one above cost only the engine.
The points of a row are near those of the row above, and near those of the picture before: that is how they are packed.

**The other way:** outlines at some grey steps as polygons, filled by the CPU, back to front. Fewer points, but the CPU walks the edges, and glows need many steps.

B01 measures both on the same pictures (bytes, points, error) before it picks one. The limits:
- all data for the film at most **12 MB**, less is better: it goes over a serial line at 10 KB/s;
- unpacking and making the engine's lists: at most 1.5 M clocks in 95 % of the pictures, 3 M in any (simulated, before x 1.22);
- `FROM` works: a place to start every few seconds;
- a picture that comes late is left out in the show, not in the unpacking.

**50 of 60.** The film has 60 pictures a second and we show 50. To take the nearest one leaves out every sixth. If that is seen as a jerk: points that belong together in two pictures can be mixed by the CPU, for little. To be judged by eye in a side by side film.

## The sound
1. **16 bits:** the film's own track as ADPCM, unpacked while it plays, through AHI. As in Garden; 9.7 MB at 44.1 kHz stereo. A smaller way is welcome if it sounds as good.
2. **`MODULE`, the default with Paula:** the song as a real module of single instruments on Paula's four channels, about 1 to 2 MB. The song is made of loops at a steady tempo and its second half repeats most of the first, with other words. The voice is the hard part: it is no instrument, so it is cut in phrases.
   What we know about it: memory of the Gravity song (`still-beta-b01/build/modtest/ig`), B05.
3. **`PAULA`** without `MODULE`: the same 16 bit track made 8 bits, as in Garden, to compare.
Once the module is as good as Paul wants it, the big track can become optional in the package.

## How we know that it is right
1. The PC draws the film from the data file with the player's own code and a model of the engine; each picture is compared with the film made as small, and a side by side film shows it.
2. The 68k code gives the PC's pictures to the pixel.
3. Speed: simulated (x 1.22 is what the board needs, measured with Masagin and Garden), then the board. Only the board's figures count.
4. The module: by notes, not by band levels, and in the end Paul's ear.

## What is taken from where
Ours, so copying is fine; name the source commit.
- **Garden** (`../elemental-square-garden`, e242b08): `src/amiga.c` (P96 and AGA screens, three buffers, the clock, AHI and Paula, arguments, STATS, keys), `src/engine.c`, `src/lines.c`, `src/c2p.h`, `src/adpcm.h`, `tools/honig` (the model), `tools/bench` (the simulator), `tools/enginecheck.py`, `agacheck.py`, `side.py`, `check.py`, the Makefile's build guards.
- **Gravity** (`../demo-intrinic`, branch `newmusic`, d1921c1): `src/player.c`, a module player with slides and volume slides.
- **Masagin** `docs/reuse.md`: what the other demos have.

## Natty (2026-12-31)

Paul: Natty, the audio unit of the core that is compatible with Arne, is the default where there is one; `TOCCATA` and `PAULA` choose another.

- There is one if the chip ID in POTGOR (`$DFF016`, bits 7-1) is 1. The registers: `doc/natty.md` in the core's repository.
- Channel 4 plays the whole track once, 16 bits stereo, from fast RAM. No interrupt of its own, no buffer to refill. The caches are written out once, after the sound is unpacked.
- A period of 80 colour clocks is 44336 Hz: 0.5 % fast, a twelfth of a semitone. The picture follows, for its clock is the CIA timer of Paula's ring, from the same crystal.
- It needs no OS, so AGA has 16 bits, too. Without the memory for that Paula plays.
- Checked: on the PC the choices and the clock, with a build that takes the emulator for a Natty (it has none, so no sound). On the board (i4a) Paul calls the sound perfect: docs/board.md.
