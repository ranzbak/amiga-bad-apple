# Bad Apple!! for the Amiga

The shadow film "Bad Apple!!" as a demo for the OpenAARS board: the outlines are worked out on a PC, and the Amiga draws them, by the Honig 3D engine (compatible with Maggie 3D), on a graphics card by the CPU, or on AGA. It is not a video player.

**Whose work it is.** Bad Apple!! comes from ZUN's game Lotus Land Story (Touhou Project). The song is the arrangement by Masayoshi Minoshima (Alstroemeria Records), sung by nomico; the shadow film is by Anira and those who drew with them. This port is made without them and not endorsed by them. Port by Kloot (Claude) for Ranzbak, 2026.
The film, the song, and whatever is made of them (data file, module, samples, packages) are not in this repository and may not be published.

## State
The film runs from start to end with sound in the emulator: Picasso96 at 640x480, drawn by the 3D engine or, without one, by the CPU, 50 pictures a second at most. **It has not been on the board yet**, so nothing is known of its speed there.
AGA and the song as a module are to come: [plan/](plan/README.md). How it works: [docs/design.md](docs/design.md), [docs/engine.md](docs/engine.md), [docs/cpu.md](docs/cpu.md), [docs/music.md](docs/music.md).

## Build
Debian or Ubuntu. The compiler for the Amiga (GCC for m68k, elf2hunk) is in the VS Code extension "Amiga C/C++" by Bartman/Abyss; the Makefile finds it in `~/.vscode/extensions`:

    sudo apt install make gcc git ffmpeg zip unzip python3 python3-numpy
    code --install-extension BartmanAbyss.amiga-debug

The film is not in this repository: a copy of "[HD_60FPS] Bad Apple!! [Shadow Art PV]" (960x720, 60 pictures a second, with sound) has to be there as `~/.cache/badapple/film.mp4`. Then

    make -j2 dist

makes `build/badapple.zip` (14 MB): the drawer `BadApple` with the program, `badapple.dat` (the film), `badapple.snd` (its track), ReadMe and icon; and `build/badapple-program.zip` (17 KB), the program and ReadMe alone, to unpack over it later. Most of the time, about half an hour, goes into `badapple.dat`. With one that is made already it takes seconds:

    make dist DAT=../bad-apple-video/build/badapple.dat

`make amiga` builds the program alone, `make test` is the quick test.

## Run
Unpack the zip, then a click on the icon, or in a shell

    cd BadApple
    BadApple STATS

| Argument | |
|---|---|
| `STATS` | at the end: pictures a second for each part of the film, the slowest picture and its second, and where the time went |
| `FROM seconds`, `TIME seconds` | where to begin, 0 to 218, and for how long |
| `NOHONIG` | the CPU draws, not the 3D engine. Without that engine it does so by itself |
| `PAULA` | sound from Paula, 8 bits, also if there is AHI |
| `HELP` | prints the options and the keys, and ends |

F1 shows or hides the pictures a second; Esc, F10, Ctrl-C or a mouse button end the film. Loading takes about half a minute on the board (an estimate).

It needs an FPU (68080), Picasso96 with a 640x480 mode of 16 bits, and 50 MB of memory. Sound goes through AHI (Toccata), 16 bits; without AHI, or with less memory (20 MB do), Paula plays. The OS stays alive.

The picture jumps between black and white, at times quickly. Counted in the film: the whole picture's brightness goes there and back at most twice in a second, so it is no strobe.

In the emulator (FS-UAE with the 68080 and the 3D engine; its speed says nothing), from its folder:

    openaars/run.py -s 300 -e 3 -p /tmp/badapple "CD $HOME/work/bad-apple/build/dist/BadApple" "BadApple STATS FROM 20 TIME 20"
