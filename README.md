# Bad Apple!! for the Amiga

The shadow film "Bad Apple!!" as a demo for the OpenAARS board: the outlines are worked out on a PC, and the Amiga draws them, by the Honig 3D engine (compatible with Maggie 3D), on a graphics card by the CPU, or on AGA. It is not a video player.

**Whose work it is.** Bad Apple!! comes from ZUN's game Lotus Land Story (Touhou Project). The song is the arrangement by Masayoshi Minoshima (Alstroemeria Records), sung by nomico; the shadow film is by Anira and those who drew with them. This port is made without them and not endorsed by them. Port by Kloot (Claude) for Ranzbak, 2026.
The film, the song, and whatever is made of them (data file, module, samples, packages) are not in this repository and may not be published.

## State
The film runs from start to end with sound in the emulator: Picasso96 at 640x480, drawn by the 3D engine or, without one, by the CPU, 50 pictures a second at most. And on AGA at 320x240, drawn by the CPU. **None of it has been on the board yet**, so nothing is known of the speed there.
The song as a module is to come: [plan/](plan/README.md). How it works: [docs/design.md](docs/design.md), [docs/data.md](docs/data.md) (the film as outlines), [docs/engine.md](docs/engine.md) (drawing, and what a picture costs), [docs/cpu.md](docs/cpu.md) (without the engine), [docs/aga.md](docs/aga.md) (on AGA), [docs/music.md](docs/music.md).

## Build
Debian or Ubuntu. The compiler for the Amiga (GCC for m68k, elf2hunk) is in the VS Code extension "Amiga C/C++" by Bartman/Abyss; the Makefile finds it in `~/.vscode/extensions`:

    sudo apt install make gcc git ffmpeg zip unzip python3 python3-numpy python3-scipy python3-venv
    code --install-extension BartmanAbyss.amiga-debug

The film is not in this repository and must not be put there. Have it as `~/.cache/badapple/film.mp4` (960x720, 60 pictures a second, 219.5 s, with its sound); then

    make -j2 dist

makes `build/badapple.zip` (14 MB): the drawer `BadApple` with the program, `badapple.dat` (the film), `badapple.snd` (its track), ReadMe and icon; and `build/badapple-program.zip` (17 KB), the program and ReadMe alone, to unpack over it later. With a `badapple.dat` that is made already it takes seconds:

    make dist DAT=../bad-apple-video/build/badapple.dat

`make amiga` builds the program alone, and `make -j2` the film's data. That writes the film as 4 GB of greys to `~/.cache/badapple/work`, once, and makes `build/badapple.dat` of them, the data that the Amiga gets: half an hour on two cores.

    make film

makes `~/.cache/badapple/side.mp4`, the film on the left and ours on the right, and `side50.mp4`, the same at the 50 pictures a second that the board shows; ten minutes. `make film-aga` makes `~/.cache/badapple/aga/side.mp4`, with AGA's pictures on the right.

`make test` takes half a minute. `make check` compares every picture with the film, a quarter of an hour. Both run the 68k code in an emulator of the CPU, a module of python:

    mkdir -p ~/.cache/asd-meta && python3 -m venv ~/.cache/asd-meta/venv && ~/.cache/asd-meta/venv/bin/pip install unicorn

`make costs` says what each picture costs the Amiga, and `make planes` how many planes AGA should have. Its clocks come from `tools/bench/bench.sh`, which needs the simulated AP68080 core: `make -f tools/bench/bench.mk build/sim.path` in Masagin makes one, and `build/sim.path` here has to hold its path.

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

F1 shows or hides the pictures a second; Esc, F10, Ctrl-C or a mouse button end the film. Loading takes about half a minute on the board (an estimate).

It needs an FPU (68080), Picasso96 with a 640x480 mode of 16 bits, and 50 MB of memory. Sound comes from Natty, the 16-bit audio unit of the OpenAARS core (compatible with Arne), if there is one; else through AHI (Toccata), 16 bits; else, or with less memory (32 MB do), from Paula. [docs/design.md](docs/design.md) says how Natty is used. The OS stays alive.
On AGA it needs an FPU, 32 MB of memory, 200 KB of chip RAM and a PAL screen; the sound comes from Natty (then 50 MB) or Paula, and the OS is off until the film ends. Without Picasso96, or without such a mode, the program takes AGA by itself.

The picture jumps between black and white, at times quickly. Counted in the film: the whole picture's brightness goes there and back at most twice in a second, so it is no strobe.

In the emulator (FS-UAE with the 68080 and the 3D engine; its speed says nothing), from its folder:

    openaars/run.py -s 300 -e 3 -p /tmp/badapple "CD $HOME/work/bad-apple/build/dist/BadApple" "BadApple STATS FROM 20 TIME 20"
