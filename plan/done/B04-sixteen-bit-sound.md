Done 2026-12-31: board run on i4a, docs/board.md; Paul: sound and images perfect

# B04 The film's own track, 16 bits

**Goal:** the track through AHI, and as 8 bits on Paula, as Garden has it (`adpcm.h`, `mkmusic.c`, 9.7 MB). With B03.

**Acceptance:** plays to the end in step with the picture; what of the CPU it takes is in STATS. Listen for clipping: the track is loud (-6.9 LUFS). A smaller file that sounds as good is welcome, but not a condition.

**Notes**
- 2026-12-31: `adpcm.h`, `mkmusic.c`, `machine.h` from Garden e242b08. `badapple.snd`: 9,680,908 bytes, 219.52 s, 44.1 kHz stereo.
- The film's AAC goes to 1.105 of what 16 bits hold (+0.9 dB): straight into 16 bits 2,802 values are cut off. So the track is made 1.2 dB quieter first. Then its loudest value is 31526 of 32767, the packing cuts off none (counted by `make test-amiga` over all 19 million), and its noise lies 30.3 dB under the sound.
- It is unpacked before the film starts, not while it plays: 39 MB for AHI, 10 MB for Paula; the board has 240. A film as long as this one takes about half a minute to load there (an estimate from Masagin's figures).
- In step, measured in FS-UAE: instead of the track a tone that says its own second (300 to 4300 Hz in each second), recorded beside pictures of the screen. The picture is ahead of the sound by 0.03 s with the Toccata (seconds 0 to 14, 74 pictures; 200 to 219, 119 pictures: 0.035) and 0.025 s behind with Paula (40 to 54, 96 pictures). The emulator's own sound buffer is in that.
- `STATS` says what of the processor the sound takes; the emulator's figure (12 % Toccata, 0.7 % Paula) says nothing about the board, where Garden had 7.1 and 0.7 %.
- 2026-12-31, found by B06: where AHI has no Toccata and only Paula, each run through `ahi_open()` leaves 64 KB of fast memory taken (emulator, `Avail FLUSH`); with `PAULA`, or with a Toccata, none. Not looked into: AHI or our calls.
