#!/bin/sh -e
# run.sh: the whole way from the film's sound to build/badapple.mod and the files for listening
cd "$(dirname "$0")"; export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
D=../../build; T=$HOME/.cache/badapple/music; mkdir -p $D
[ -f $T/rest.npy ] && [ $T/rest.npy -nt stems.py ] || nice -n 19 python3 stems.py
nice -n 19 python3 module.py $D/badapple.mod > $D/module.txt; tail -1 $D/module.txt
gcc -O2 -Wall -o $D/render render.c ../../src/player.c
$D/render $D/badapple.mod 219.52 > $D/badapple.raw
nice -n 19 python3 cmp.py > $D/cmp.txt; tail -1 $D/cmp.txt
nice -n 19 python3 checks.py > $D/checks.txt; cat $D/checks.txt
