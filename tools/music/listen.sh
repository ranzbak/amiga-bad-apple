#!/bin/sh -e
# listen.sh: module.m4a and original.m4a, equally loud, and the film with the module's sound, in ~/.cache/badapple
cd "$(dirname "$0")"; H=$HOME/.cache/badapple; R="-f s16le -ar 48000 -ac 2 -i ../../build/badapple.raw"
loud() { ffmpeg -hide_banner -nostats "$@" -af ebur128 -f null - 2>&1 | awk '/^ *I:/{v=$2} END{print v}'; }
a=$(loud $R); b=$(loud -vn -i $H/film.mp4); t=-16; echo "loudness: module $a, song $b LUFS; both files $t"
g() { awk "BEGIN{print $t-($1)}"; }
nice -n 19 ffmpeg -v error -y $R -af volume=$(g $a)dB -c:a aac -b:a 256k $H/module.m4a
nice -n 19 ffmpeg -v error -y -vn -i $H/film.mp4 -af volume=$(g $b)dB,aresample=48000 -c:a aac -b:a 256k $H/original.m4a
nice -n 19 ffmpeg -v error -y -i $H/film.mp4 $R -map 0:v -map 1:a -af volume=$(g $a)dB -c:v copy -c:a aac -b:a 256k -shortest $H/film-with-module.mp4
