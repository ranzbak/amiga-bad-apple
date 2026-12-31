# Bad Apple!! for the Amiga

The shadow film "Bad Apple!!" as a demo for Amigas with a 68080: the OpenAARS board and the Vampire. A PC works out the outlines of the film, and the Amiga draws them, at up to 50 pictures a second. It is not a video player.

It draws in one of three ways, and takes the first one that is there:

1. **RTG with the 3D engine:** 640x480 on a graphics card (Picasso96), drawn by OpenAARS's Honig, which is compatible with Maggie 3D
2. **RTG without it:** the same picture, drawn by the CPU
3. **AGA:** 320x240 in 32 greys, drawn by the CPU, with the OS switched off

The sound is the song itself: 16 bits from Natty (compatible with Arne) or a Toccata, else 8 bits from Paula.

**Whose work it is.** Bad Apple!! comes from ZUN's game Lotus Land Story (Touhou Project). The song is the arrangement by Masayoshi Minoshima (Alstroemeria Records), sung by nomico; the shadow film is by Anira and those who drew with them. This port is made without them and not endorsed by them. Port by Kloot (Claude) for Ranzbak, 2026.
The film, the song, and whatever is made of them (data file, module, samples, packages) are not in this repository and may not be published.

## How fast it is
The whole film on the OpenAARS board, core image i4a, 2026-12-31 ([docs/board.md](docs/board.md)):

| | pictures a second | slowest picture | longer than 1/25 s |
|---|---|---|---|
| RTG, 3D engine | 49.6 | 35.2 ms | none |
| AGA | 49.7 | 30.9 ms | none |
| RTG, CPU (`NOHONIG`) | not measured; it should fall below 25 for some 5 seconds of the film | | |

### On a Vampire
**Nobody has tried it on one yet.** What the code does there:
- It uses the 3D engine only if the word at `$DFF3EA` is 12847, the core number of OpenAARS. A Vampire with another core number gets the CPU's drawing.
- It plays by Arne if the chip ID in POTGOR (`$DFF016`) is 1. If the sound is wrong, `PAULA` and `TOCCATA` choose another.
- A 68040 or 68060 with AGA and no graphics card starts, too (tried in an emulator only, for two seconds of the film); how fast that is on a real one is not known.

## How it works
[docs/design.md](docs/design.md) has the outline, [docs/data.md](docs/data.md) the film as outlines, [docs/engine.md](docs/engine.md) drawing and what a picture costs, [docs/cpu.md](docs/cpu.md) the way without the engine, [docs/aga.md](docs/aga.md) AGA. [docs/music.md](docs/music.md) is about the song as a Paula module: made, but the program does not use it. The tasks and their results are in [plan/](plan/README.md).

## Build
Debian or Ubuntu. The compiler for the Amiga (GCC for m68k, elf2hunk) is in the VS Code extension "Amiga C/C++" by Bartman/Abyss; the Makefile finds it in `~/.vscode/extensions`:

    sudo apt install make gcc git ffmpeg zip unzip python3 python3-numpy python3-scipy python3-venv
    code --install-extension BartmanAbyss.amiga-debug

The film is not in this repository and must not be put there. Have it as `~/.cache/badapple/film.mp4` (960x720, 60 pictures a second, 219.5 s, with its sound); then

    make -j2 dist

makes `build/badapple.zip` (14 MB): the drawer `BadApple` with the program, `badapple.dat` (the film), `badapple.snd` (its track), ReadMe and icon; and `build/badapple-program.zip` (28 KB), the program and ReadMe alone, to unpack over it later. With a `badapple.dat` that is made already it takes seconds:

    make dist DAT=/path/to/badapple.dat

`make amiga` builds the program alone, and `make -j2` the film's data. That writes the film as 4 GB of greys to `~/.cache/badapple/work`, once, and makes `build/badapple.dat` of them, the data that the Amiga gets: half an hour on two cores.

    make film

makes `~/.cache/badapple/side.mp4`, the film on the left and ours on the right, and `side50.mp4`, the same at the 50 pictures a second that the board shows; ten minutes. `make film-aga` makes `~/.cache/badapple/aga/side.mp4`, with AGA's pictures on the right.

`make test` takes half a minute. `make check` compares every picture with the film, a quarter of an hour. Both run the 68k code in an emulator of the CPU, a module of python:

    mkdir -p ~/.cache/asd-meta && python3 -m venv ~/.cache/asd-meta/venv && ~/.cache/asd-meta/venv/bin/pip install unicorn

`make costs` says what each picture costs the Amiga, and `make planes` how many planes AGA should have. Its clocks come from `tools/bench/bench.sh`, which needs the simulated AP68080 core, which is not public: `make -f tools/bench/bench.mk build/sim.path` in [Masagin](https://github.com/ranzbak/amiga-masagin) makes one, and `build/sim.path` here has to hold its path.

## Run
Unpack the zip, then a click on the icon, or in a shell

    cd BadApple
    BadApple STATS

| Argument | |
|---|---|
| `STATS` | at the end: pictures a second for each part of the film, the slowest picture and its second, and where the time went |
| `FROM seconds`, `TIME seconds` | where to begin, 0 to 218, and for how long |
| `NOHONIG` | the CPU draws, not the 3D engine. Without that engine it does so by itself |
| `PAULA` | sound from Paula, 8 bits, also if there is something better |
| `TOCCATA` | sound from the Toccata, through AHI, also if there is a Natty; not with `AGA` |
| `AGA` | 320x240 on AGA, with the OS switched off, also if there is a graphics card |
| `HELP` | prints the options and the keys, and ends |

F1 shows or hides the pictures a second; Esc, F10, Ctrl-C or a mouse button end the film. Loading takes 23 seconds on the board.

It needs an FPU (68080, 68060 or 68040), Picasso96 with a 640x480 mode of 16 bits (R5G6B5), and 50 MB of memory. Sound comes from Natty, the 16-bit audio unit of the OpenAARS core (compatible with Arne), if there is one; else through AHI (Toccata), 16 bits; else, or with less memory (32 MB do), from Paula. [docs/design.md](docs/design.md) says how Natty is used. The OS stays alive.
On AGA it needs an FPU, 32 MB of memory, 200 KB of chip RAM and a PAL screen; the sound comes from Natty (then 50 MB) or Paula, and the OS is off until the film ends. Without Picasso96, or without such a mode, the program takes AGA by itself.

The picture jumps between black and white, at times quickly. Counted in the film: the whole picture's brightness goes there and back at most twice in a second, so it is no strobe.

In the emulator, a build of FS-UAE with the 68080 and the 3D engine that is not published (its speed says nothing), from its folder:

    openaars/run.py -s 300 -e 3 -p /tmp/badapple "CD $HOME/work/bad-apple/build/dist/BadApple" "BadApple STATS FROM 20 TIME 20"
