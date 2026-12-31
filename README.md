# Bad Apple!! for the Amiga

The shadow film "Bad Apple!!" as a demo for the OpenAARS board: the outlines are worked out on a PC, and the Amiga draws them, by the Honig 3D engine (compatible with Maggie 3D), on a graphics card by the CPU, or on AGA. It is not a video player.

**Whose work it is.** Bad Apple!! comes from ZUN's game Lotus Land Story (Touhou Project). The song is the arrangement by Masayoshi Minoshima (Alstroemeria Records), sung by nomico; the shadow film is by Anira and those who drew with them. This port is made without them and not endorsed by them. Port by Kloot (Claude) for Ranzbak, 2026.
The film, the song, and whatever is made of them (data file, module, samples, packages) are not in this repository and may not be published.

## Build
Debian or Ubuntu. The compiler for the Amiga (GCC for m68k) is in the VS Code extension "Amiga C/C++" by Bartman/Abyss; the Makefile finds it in `~/.vscode/extensions`:

    sudo apt install make gcc git ffmpeg python3 python3-numpy python3-scipy python3-venv
    code --install-extension BartmanAbyss.amiga-debug

The film is not in this repository and must not be put there. Have it as `~/.cache/badapple/film.mp4` (960x720, 60 pictures a second, 219.5 s, with its sound); then

    make -j2

That writes the film as 4 GB of greys to `~/.cache/badapple/work`, once, and makes `build/badapple.dat` of them, the data that the Amiga gets: half an hour on two cores.

    make film

makes `~/.cache/badapple/side.mp4`, the film on the left and ours on the right, and `side50.mp4`, the same at the 50 pictures a second that the board shows; ten minutes.

`make test` takes about a minute. `make check` compares every picture with the film, a quarter of an hour. Both run the 68k code in an emulator of the CPU, a module of python:

    mkdir -p ~/.cache/asd-meta && python3 -m venv ~/.cache/asd-meta/venv && ~/.cache/asd-meta/venv/bin/pip install unicorn

`make costs` says what each picture costs the Amiga. Its clocks come from `tools/bench/bench.sh`, which needs the simulated AP68080 core: `make -f tools/bench/bench.mk build/sim.path` in Masagin makes one, and `build/sim.path` here has to hold its path.

## State
The film's data and the drawing by the 3D engine are there and checked on the PC ([docs/data.md](docs/data.md), [docs/engine.md](docs/engine.md)); there is no program for the Amiga yet. [plan/](plan/README.md), [docs/design.md](docs/design.md).
