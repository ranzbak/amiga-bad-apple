# make         build/badapple.dat from the film
# make film    ~/.cache/badapple/side.mp4: the film left, ours right, with sound; and side50.mp4, 50 pictures a second, as the board shows it
# make film-aga  ~/.cache/badapple/aga/side.mp4, the same with AGA's pictures
# make planes  how many planes AGA should have: the table of docs/aga.md, and a sheet of pictures
# make test    a quick one, about a minute; make check is the long one
# make check   every picture against the film, and the 68k's code against the PC's (half an hour)
# make costs   what each picture costs: the tables of docs/engine.md and docs/aga.md; make costs-cpu: the table of docs/cpu.md
FILM = $(HOME)/.cache/badapple/film.mp4
SIDE = $(HOME)/.cache/badapple/side.mp4
SIDE50 = $(HOME)/.cache/badapple/side50.mp4
SIDE_AGA = $(HOME)/.cache/badapple/aga/side.mp4
# 4 GB: the film as 640x480 bytes of grey
GREY = $(HOME)/.cache/badapple/work/film60.gray
# a python 3 with the module unicorn
UNICORN = $(HOME)/.cache/asd-meta/venv/bin/python3
PYTHON = nice -n 19 python3 -I

all: build/badapple.dat

$(GREY): $(FILM)
	mkdir -p $(@D)
	nice -n 19 ffmpeg -nostdin -v error -y -threads 2 -i $< -an -vf scale=640:480:flags=area,format=gray -fps_mode passthrough -f rawvideo $@

build/vector: tools/vector.c src/film.h src/format.h | build
	gcc -O3 -march=native -ffast-math -Wall -Wextra -Wno-parentheses -o $@ $< -lm
build/pack: tools/pack.c src/film.h src/format.h | build
	gcc -O2 -Wall -Wextra -Wno-parentheses -o $@ $<
# 10973 pictures in parts of 500, 0.1 to 0.2 s each: make -j2 does two parts at a time
PARTS = $(foreach n,$(shell seq 0 500 10500),build/part$(n))
$(PARTS): build/part%: build/vector $(GREY)
	nice -n 19 build/vector $(GREY) $* $$(( $* < 10500 ? 500 : 473 )) 1 > $@
build/badapple.dat: build/pack $(PARTS)
	build/pack $@ $(PARTS)

# the player's code on the PC, with the model of the 3D engine
PLAY = src/film.c src/engine.c src/cpu.c tools/honig/model.c
HEADERS = $(wildcard src/*.h tools/honig/*.h)
build/play: tools/play.c $(PLAY) src/film_half.c $(HEADERS) | build
	gcc -g -O2 -DHOST -Wall -Wextra -Wno-parentheses -o $@ $(filter %.c,$^) -lm
# the same with checks of each access
build/play_san: tools/play.c $(PLAY) src/film_half.c $(HEADERS) | build
	gcc -g -O1 -fsanitize=address,undefined -fno-sanitize=shift -fno-sanitize-recover -DHOST -w -o $@ $(filter %.c,$^) -lm

# the same for AGA
build/playaga: tools/playaga.c src/aga.c src/film.c src/film_half.c $(HEADERS) | build
	gcc -g -O2 -DHOST -Wall -Wextra -Wno-parentheses -o $@ tools/playaga.c src/aga.c
build/playaga_san: tools/playaga.c src/aga.c src/film.c src/film_half.c $(HEADERS) | build
	gcc -g -O1 -fsanitize=address,undefined -fno-sanitize=shift -fno-sanitize-recover -DHOST -w -o $@ tools/playaga.c src/aga.c

# the 68k's. The Bartman/Abyss "Amiga C/C++" VSCode extension brings the compiler. -malign-int alone makes GCC pass each 32-bit argument in two halves
TOOLS = $(lastword $(wildcard $(HOME)/.vscode/extensions/bartmanabyss.amiga-debug-*/bin/linux))
CROSS = $(TOOLS)/opt/bin/m68k-amiga-elf-
M68K = -m68060 -mhard-float -malign-int -mno-strict-align -O3 -fno-math-errno -ffinite-math-only -fno-signed-zeros -fno-trapping-math -nostdlib -fomit-frame-pointer \
  -fno-tree-loop-distribute-patterns -fsingle-precision-constant
flags:
	@echo $(M68K)
# no warning, no library, no jump that elf2hunk breaks, no instruction that a 68060 leaves to software: from Masagin
BAD = \s(fint\.|fintx|fmovecr|f[sd]?(sin|cos|tan|etox|log|mod|rem|scale|sgl)|(mul|div)[su]\.l .*,d[0-7],d[0-7]|movep)
build/render68k.elf: src/film.c src/engine.c src/cpu.c $(HEADERS) | build
	$(CROSS)gcc $(M68K) -Wall -Wextra -Wno-parentheses -Werror -flto -flto-partition=one -Wl,--emit-relocs,-Ttext=0x1000,-e,engine_open,-u,engine_picture,-u,engine_run,-u,cpu_open,-u,cpu_picture $(filter %.c,$^) -o $@
	@! $(CROSS)objdump -d $@ | grep -E '$(BAD)' || { echo "$@: not for a 68060"; false; }
	@! $(CROSS)objdump -r $@ | grep R_68K_PC32 || { echo "$@: a jump that elf2hunk breaks"; false; }
build/renderaga68k.elf: src/aga.c src/film.c src/film_half.c $(HEADERS) | build
	$(CROSS)gcc $(M68K) -Wall -Wextra -Wno-parentheses -Werror -flto -flto-partition=one -Wl,--emit-relocs,-Ttext=0x1000,-e,aga_open,-u,aga_buffer,-u,aga_picture $< -o $@
	@! $(CROSS)objdump -d $@ | grep -E '$(BAD)' || { echo "$@: not for a 68060"; false; }
	@! $(CROSS)objdump -r $@ | grep R_68K_PC32 || { echo "$@: a jump that elf2hunk breaks"; false; }
build/aga.so: src/aga.c src/film.c src/film_half.c $(HEADERS) | build
	gcc -O2 -DHOST -w -shared -fPIC -o $@ $<
build/engine.so: $(PLAY) $(HEADERS) | build
	gcc -O2 -DHOST -w -shared -fPIC -o $@ $(PLAY) -lm

film: build/play build/badapple.dat $(GREY)
	$(PYTHON) tools/side.py $^ $(FILM) $(SIDE) 60
	$(PYTHON) tools/side.py $^ $(FILM) $(SIDE50) 50
film-aga: build/playaga build/badapple.dat $(GREY)
	mkdir -p $(SIDE_AGA:/side.mp4=)
	$(PYTHON) tools/side.py $^ $(FILM) $(SIDE_AGA) 50 aga
planes: build/badapple.dat $(GREY)
	mkdir -p $(SIDE_AGA:/side.mp4=)
	$(PYTHON) tools/planes.py $^ $(SIDE_AGA:side.mp4=planes.png)

build/broken_test: tests/broken_test.c src/film.c src/film.h src/format.h | build
	gcc -g -O1 -fsanitize=address,undefined -fno-sanitize=shift,signed-integer-overflow -fno-sanitize-recover -DHOST -Wall -Wextra -Wno-parentheses -o $@ $(filter %.c,$^)
build/cpu_test: tests/cpu_test.c $(PLAY) $(HEADERS) | build
	gcc -g -O2 -DHOST -Wall -Wextra -Wno-parentheses -o $@ $(filter %.c,$^) -lm
build/cpu_test_san: tests/cpu_test.c $(PLAY) $(HEADERS) | build
	gcc -g -O1 -fsanitize=address,undefined -fno-sanitize=shift -fno-sanitize-recover -DHOST -w -o $@ $(filter %.c,$^) -lm
test: build/cpu_test build/cpu_test_san build/broken_test build/play_san build/play build/render68k.elf build/engine.so build/playaga_san build/renderaga68k.elf build/aga.so build/badapple.dat $(GREY)
	nice -n 19 build/broken_test build/badapple.dat
	nice -n 19 build/play_san build/badapple.dat 0 157 70 costs > /dev/null
	nice -n 19 build/play_san build/badapple.dat 0 157 70 half > /dev/null
	nice -n 19 $(UNICORN) tools/enginecheck.py build/render68k.elf build/engine.so build/badapple.dat 0 397
	nice -n 19 build/playaga_san build/badapple.dat 0 700 16 > /dev/null
	nice -n 19 $(UNICORN) tools/agacheck.py build/renderaga68k.elf build/aga.so build/badapple.dat 397
	nice -n 19 build/cpu_test build/badapple.dat 250
	nice -n 19 build/cpu_test_san build/badapple.dat 2200
	$(PYTHON) tools/check.py build/play build/badapple.dat $(GREY) 50

check: test
	nice -n 19 build/cpu_test build/badapple.dat 6
	nice -n 19 $(UNICORN) tools/enginecheck.py build/render68k.elf build/engine.so build/badapple.dat 0 37
	nice -n 19 $(UNICORN) tools/agacheck.py build/renderaga68k.elf build/aga.so build/badapple.dat 37
	$(PYTHON) tools/check.py build/play build/badapple.dat $(GREY)

costs: build/play build/playaga build/badapple.dat
	$(PYTHON) tools/costs.py build/play build/badapple.dat tools/bench/clocks.txt
	$(PYTHON) tools/costs.py build/playaga build/badapple.dat tools/bench/clocks_aga.txt
costs-cpu: build/play build/badapple.dat tools/bench/cpuclocks.txt
	$(PYTHON) tools/costs.py $^ cpu

build:
	mkdir -p $@

.PHONY: all film film-aga planes test check costs costs-cpu flags
.DELETE_ON_ERROR:
include music.mk amiga.mk
