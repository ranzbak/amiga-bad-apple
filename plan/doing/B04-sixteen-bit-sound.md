# B04 The film's own track, 16 bits

**Goal:** the track through AHI, and as 8 bits on Paula, as Garden has it (`adpcm.h`, `mkmusic.c`, 9.7 MB). With B03.

**Acceptance:** plays to the end in step with the picture; what of the CPU it takes is in STATS. Listen for clipping: the track is loud (-6.9 LUFS). A smaller file that sounds as good is welcome, but not a condition.

**Notes**
- 2026-12-31: `adpcm.h`, `mkmusic.c`, `machine.h` from Garden e242b08. `badapple.snd`: 9,680,908 bytes, 219.52 s, 44.1 kHz stereo.
- The film's AAC goes to 1.105 of what 16 bits hold (+0.9 dB): straight into 16 bits 2,802 values are cut off. So the track is made 1.2 dB quieter first. Then its loudest value is 31526 of 32767, the packing cuts off none (counted by `make test-amiga` over all 19 million), and its noise lies 30.3 dB under the sound.
- It is unpacked before the film starts, not while it plays: 39 MB for AHI, 10 MB for Paula; the board has 240. A film as long as this one takes about half a minute to load there (an estimate from Masagin's figures).
