# The song as a module

`make -f music.mk music` makes `build/badapple.mod` and, in `~/.cache/badapple`, `module.m4a`, `original.m4a` (both -16 LUFS) and `film-with-module.mp4`. `make -f music.mk test-player` tests the player. It needs the film (`~/.cache/badapple/film.mp4`), ffmpeg, gcc, and Python with numpy, scipy and matplotlib. Nothing that is made from the song goes into git.

All figures here are measured on the PC, on what `src/player.c` plays. Nobody has listened to it yet, and it has not run on the board.

## What the song is
138 beats a minute, exact; a bar is 1.739 s. The first beat is 1.3718 s into the film. Bars are counted from there.

| bars | seconds | |
|---|---|---|
| 0-7 | 1.4-15.3 | kick, hats, a quiet bongo; noise swells, then a stop |
| 8-15 | 15.3-29.2 | riff in E flat minor |
| 16-47 | 29.2-84.8 | voice; four bars E flat, E flat, B, D flat, from bar 32 on B, D flat, E flat, E flat |
| 48-63 | 84.8-112.7 | voice over pads, no drums; 62.9 to 63.5 the voice alone |
| 64-71 | 112.7-126.6 | the riff again, brighter |
| 72-103 | 126.6-182.2 | **bars 16-47 again: the same recording of the voice**, over synths that run freely |
| 104-119 | 182.2-210.1 | voice over the pads of 48-63, half a tone higher; other singing |
| 120-124 | 210.1-217 | kick, crash, a held chord that stops |

The recording has three small jumps, measured on the kicks: -7.2 ms at bar 16, +13.0 ms at bar 72, +18.8 ms at 103.7.

## How it is taken apart (`stems.py`)
- **Voice, bars 16-47:** the two takes are laid on each other to a fraction of a sample. What both have is voice and drums, what differs is synths; that gives each spot of the spectrum its share. The drums come off as the median of 98 beats.
- **Voice, bars 48-63 and 104-119:** sung once. The pad stands still inside a chord, the voice moves.
- The first words of both begin before the bar, over the band; they are found against the same half bar without them.
- **The band** (`rest.npy`) is the song less the voice. The riff bars come from 64-71 and 8-15, where nobody sings; those in B and D flat from up to six bars each, every spot of the spectrum from the bar where the voice is least.

## The module (`module.py`)
Voice on channels 0 (left) and 1 (right), the same sample, so it is in the middle and costs two channels but no memory. The band on 2 (right) and 3 (left).
The band's samples are **whole bars of the riff with the kick and the hat inside**, not single notes. That is the price of the voice in the middle: kick, hat, bass and riff share what is left, and hard left kick against hard right riff would be further from this nearly mono song. They are not slices picked by likeness: each is one musical bar, it always stands where that bar stands in the song, and it starts on the kick.
Pads are loops with their bass; left and right start at different places in the loop, so they are wide and only the bass is the same. The second time they play half a tone higher.

One pattern is two bars, 32 rows a bar, 3 ticks a row. The first pattern is the film's silence: 58 rows of one tick and 6 of three, 76 ticks = 1.3768 s. **So row 0 is the film's time 0 and there is no offset to set.** Because of the jumps the module is behind the film's own sound by 5.8 ms (bars 0-15) and 13.0 ms (16-71), level with it (72-103), and 18.9 ms ahead from 103.7 on. The module itself keeps one tempo.

| instrument | samples | bytes | rate Hz |
|---|---|---|---|
| voice, 108 s | 11 | 1,345,450 | 11,745 (bars 16-47), 12,445 (the rest) |
| riff, bright: E flat (3 bars), B, D flat, rolls, crashes, the end of a part | 5 | 308,646 | 19,705 |
| riff, dark: 3 bars and a crash | 3 | 98,830 | 16,196 |
| pads with bass | 4 | 107,302 | 14,779 |
| kick, alone / after 1 / after 2 sixteenths | 3 | 22,488 | 19,705 |
| last chord | 1 | 27,294 | 15,694 |
| hats and bongo | 1 | 20,470 | 15,694 |
| kick and crash | 1 | 8,566 | 19,705 |
| noise | 1 | 4,658 | 19,705 |
| **all** | **30** | **1,943,704** | |

With 42 patterns the file is 1,987,796 bytes. `build/module.txt` lists every sample.

**Chip RAM:** all samples at once are 1.94 MB, too much beside anything else in 2 MB. The voice plays in order, so two buffers of 131,072 bytes that are filled from fast RAM in turn do: about 0.86 MB for the whole song, if the band, pads and drums stay in chip RAM. The next voice sample must be copied in the 9 s before it is due. The player has no such step yet.

## The player
`src/player.c` is Gravity's (`../demo-intrinic`, branch `newmusic`, d1921c1); only `MOD_TEMPO` changed, to 138. The module uses effects 9, A, C and F (F below 32 only); the test covers those, 1 and 2, loops and the end. With the CIA's whole numbers (12,851 for 12,851.07) it drifts 1.2 ms over the song, by calculation.
libopenmpt plays it at the same loudness within 0.1 dB, but rounds the tempo and drifts 130 ms, so do not judge the timing in another player.

## Measured
- **Levels** (`build/cmp.txt`; two bars at a time, 12 bands): mean difference per band 0.5 to 1.6 dB up to 6.3 kHz, about 2 dB above.
- **Notes** (`notes.py`, `pics.py`): seen as pictures in half tones for most of the parts (bars 4-8, 14-18, 24-32, 36-40, 44-52, 60-64, 84-88, 100-110, 112-122). Where synths run freely two takes of the same bar in the song are no more alike than song and module are.
- **Holes:** 300-3500 Hz too quiet by over 6 dB in 0 to 0.3 % of the time, but 10 % in the opening. (Gravity's module by hand had 5.5 %.)
- **Voice:** as loud as in the song within 1 dB.
- **Timing** (`build/checks.txt`): each hit within 0.8 ms of the song's grid, no drift; and all of it 0.7 ms late, which is the wait in Gravity's interrupt. Only 197 of 365 beats are alike enough to measure.
- **Clicks:** 4 of 472 cuts are over -6 dB against what sounds beside them, none over -4.8.

## Not like the song
- Bars 8-47 and 64-103 (15-85 s, 113-182 s) are mono. The song's side is 8 to 12 dB under its middle there.
- Bars 40-47 and 96-103 (71-85 s, 168-182 s): the wide noise over 6 kHz is 2 to 4 dB too quiet.
- Bars 31 and 87 (55 and 153 s): the pulsing noise before the next part is missing, and there is one kick too many.
- Voice: nothing over 5.9 kHz (6.2 in the parts without drums) but Paula's images, so its s is duller or rougher. Between its tones some of the band is left in it.
- Bars 6-7 (12-15 s): the swell is 2 dB too thin in 1-4 kHz.
- Bars 16-23: riff bars in B and D flat are the bright ones, about 2 dB too bright over 2.5 kHz.
- Bars 106 and 110: the bass has no octave below. Bars 112-119: a quiet A sharp and B in the pad that the song leaves out here.
- The same riff bar is the same each time; in the song the synths differ a little.

## If the limits go
- **More samples or a bigger file:** the riff in stereo + 0.41 MB; bright bars for 40-47 and 96-103 + 0.14 MB; the voice up to 8 kHz + 0.39 MB.
- **Voice as 4 bits, unpacked into chip RAM by the player:** - 0.67 MB, and it goes well with the two buffers above. Not tried.
- **More than 4 channels, mixed by the CPU:** the kick, hat and riff could be instruments of their own in the middle, and the riff's samples smaller. That is the way to a module of notes instead of bars.
