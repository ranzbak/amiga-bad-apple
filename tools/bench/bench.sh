#!/bin/bash
# bench.sh 600,2915 : the CPU's part of these pictures (of the data file, 50 a second), simulated on an AP68080 in RTL, clocks for each beside what the PC says they should give. Some seconds to half a minute a picture.
# Needs build/sim.path, the simulator's path (Masagin's tools/bench/bench.mk makes one). ACK: clocks before the first beat of the memory (28, as on the board).
# AGA=1: the pictures for AGA, only warm, without the way to chip RAM: aga.c.
# CPU=1: the way without the engine, drawing and all (cpu.c); needs the simulator of cardsim.sh. CARD: clocks before a write to the card ends: with 7 a long takes 12.1, on the board 12.3.
# WARM=1: only warm. PROFILE=1: where the clocks go, instead, warm; FUNCS: functions to show line by line. After Garden's (e242b08)
set -e -o pipefail
cd "$(dirname "$0")/../.."
T=$(ls -d ~/.vscode/extensions/bartmanabyss.amiga-debug-*/bin/linux/opt/bin | tail -1)/m68k-amiga-elf-
sim=$(cat build/sim.path) dat=${DAT:-build/badapple.dat} d=$PWD/build/bench
mkdir -p "$d"; export TMPDIR=$d
size="-DDATSIZE=$(stat -c %s $dat) -DNO_ENGINE -DONLY_WARM=$([ "$PROFILE$WARM" ] && echo 1 || echo 0)"
name=main model=tools/honig/model.c
[ -z "$CPU" ] || name=cpu
[ -z "$AGA" ] || name=aga model=
main="tools/bench/$name.c$([ "$AGA" ] || echo ' src/film.c')"
gcc -O2 -DHOST "-DPICTURES=$1" $size -Wno-parentheses $main $model -lm -o "$d/host"
"$d/host" $dat > "$d/names"
# as the Makefile does it for the program
${T}gcc $(make -s flags) -g -flto -flto-partition=one -fwhole-program "-DPICTURES=$1" $size -w -Wl,--defsym=OFF=0,-T,tools/bench/ld.x $main src/mem.c -o "$d/elf" 2>&1 | { grep -v RWX || true; }
python3 tools/bench/elf2bin.py "$d/elf" "$d/bin"
python3 -I - "$d/bin" $dat > "$d/hex" <<'P'
import sys
for f, at in zip(sys.argv[1:], (0, 0x200000)):
    b = open(f, 'rb').read(); print('@%x' % (at // 2)); print(*(b[i:i + 2].hex() for i in range(0, len(b), 2)), sep='\n')
P
run="nice -n 19 stdbuf -oL $sim +prog=$d/hex +timeout=${CLOCKS:-300000000} +slowack=${ACK:-28} +cardack=${CARD:-7}"
if [ -n "$PROFILE" ]; then $run +commits | python3 tools/bench/prof.py "$d/elf" "$T" $FUNCS; exit; fi
$run > "$d/log" || true
python3 tools/bench/join.py "$d/names" "$d/log"
