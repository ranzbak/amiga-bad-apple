# The program for the Amiga, its sound and its packages. The Makefile brings the compiler and its flags
# make amiga          build/BadApple
# make dist           build/badapple.zip, all of it, and build/badapple-program.zip, the program and its ReadMe
# make dist DAT=file  with a data file that is made already, instead of half an hour of making it
DAT = build/badapple.dat
amiga: build/BadApple
build/badapple.elf: src/amiga.c src/film.c src/engine.c src/cpu.c src/aga.c src/mem.c $(HEADERS) | build
	$(CROSS)gcc $(M68K) -Wall -Wextra -Wno-parentheses -Wno-pointer-sign -Wno-volatile-register-var -Wno-array-bounds -Werror -g -flto -flto-partition=one -fwhole-program \
	  -Wl,--emit-relocs,-Ttext=0 $(filter %.c,$^) -o $@
build/BadApple: build/badapple.elf
	@! $(CROSS)objdump -d $< | grep -E '$(BAD)' || { echo "$<: not for a 68060"; false; }
	@! $(CROSS)objdump -r $< | grep R_68K_PC32 || { echo "$<: a jump that elf2hunk breaks"; false; }
	$(TOOLS)/elf2hunk $< $@ > /dev/null
# The film's own track. Out of its AAC it goes 0.9 dB over the most that 16 bits hold: made 1.2 dB quieter, nothing is cut off, and the packing has some room
build/badapple.pcm: $(FILM) | build
	nice -n 19 ffmpeg -nostdin -loglevel error -y -threads 1 -i $< -vn -af volume=-1.2dB -ac 2 -ar 44100 -f s16le -c:a pcm_s16le $@
build/mkmusic: tools/mkmusic.c src/adpcm.h | build
	gcc -O2 -Wall -Wextra $< -o $@
build/badapple.snd: build/mkmusic build/badapple.pcm
	nice -n 19 build/mkmusic 44100 < build/badapple.pcm > $@
build/BadApple.info: tools/mkicon.py | build
	$(PYTHON) $< build
dist: build/badapple.zip build/badapple-program.zip
build/badapple.zip: build/BadApple $(DAT) build/badapple.snd build/BadApple.info src/ReadMe
	rm -rf build/dist $@; mkdir -p build/dist/BadApple
	cp build/BadApple build/badapple.snd build/BadApple.info src/ReadMe build/dist/BadApple
	cp $(DAT) build/dist/BadApple/badapple.dat
	cp build/Drawer.info build/dist/BadApple.info
	cd build/dist && nice -n 19 zip -qrX ../badapple.zip BadApple BadApple.info
build/badapple-program.zip: build/badapple.zip
	rm -f $@; cd build/dist && zip -qX ../badapple-program.zip BadApple/BadApple BadApple/ReadMe
build/machine_test: tests/machine_test.c src/machine.h src/adpcm.h | build
	gcc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover -Wall -Wextra $< -lm -o $@
test-amiga: build/machine_test build/badapple.snd build/badapple.pcm build/BadApple
	build/machine_test build/badapple.snd build/badapple.pcm
test: test-amiga
.PHONY: amiga dist test test-amiga
