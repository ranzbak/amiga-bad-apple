# Board runs

## Bad Apple 0.1 (86075b8), AGA 320x240, drawn by the CPU, Natty, core image i4a, 2026-12-31

Paul's photo of `BadApple AGA STATS`, the whole film. Times in ms.

| Part | fps | Drawing | KB to chip RAM | Slowest | At second |
|---|---|---|---|---|---|
| apple | 50.0 | 6.6 | 10.2 | 24.0 | 11.8 |
| broom | 49.8 | 7.5 | 9.6 | 25.4 | 15.9 |
| bat wings | 49.9 | 7.2 | 11.7 | 20.0 | 34.8 |
| glass wings | 49.5 | 11.8 | 15.5 | 30.9 | 56.1 |
| tree | 49.1 | 10.7 | 15.3 | 29.3 | 62.8 |
| boat | 49.9 | 7.8 | 11.1 | 23.8 | 83.3 |
| fire | 49.6 | 11.2 | 15.6 | 26.8 | 94.2 |
| moon | 49.1 | 13.6 | 15.2 | 30.9 | 110.2 |
| trio | 49.5 | 11.7 | 16.2 | 25.3 | 115.2 |
| parasol | 49.9 | 8.7 | 12.6 | 23.4 | 139.3 |
| chain | 49.9 | 8.8 | 12.7 | 20.1 | 178.8 |
| petals | 49.9 | 10.5 | 15.5 | 20.1 | 194.4 |
| yin yang | 49.9 | 7.7 | 12.0 | 20.5 | 210.5 |
| **ALL** | **49.7** | 9.3 | 13.1 | 30.9 | 110.2 |

- 10,860 pictures; longer than 1/50 s: 218 (2.0 %), than 1/25 s: none. The slowest is 32 fps. Expected were 15 % and 19 pictures: the estimate was too careful, and why was not looked into.
- Played by Natty with the OS off, 219.4 s of film in 218.298 s. Loading took 23.2 s, flip and wait 10.8 ms a picture.
- So the clock limit in the converter (`MOST` in tools/vector.c) is not needed.
- The photo is slanted: a digit may be read wrong.

## Bad Apple 0.1 (86075b8), 640x480, 3D engine, Natty, core image i4a (AP68080 6519121), 2026-12-31

Paul's photo of `BadApple STATS`, the whole film. Times in ms.

| Part | fps | Lists | Engine | Slowest | At second |
|---|---|---|---|---|---|
| apple | 50.2 | 6.4 | 2.8 | 27.4 | 11.8 |
| broom | 50.0 | 6.7 | 3.7 | 28.9 | 15.9 |
| bat wings | 50.1 | 6.2 | 3.3 | 20.6 | 28.5 |
| glass wings | 48.7 | 12.0 | 2.4 | 35.2 | 50.4 |
| tree | 48.7 | 9.1 | 3.3 | 34.0 | 63.0 |
| boat | 49.9 | 8.3 | 2.4 | 30.5 | 83.3 |
| fire | 49.2 | 11.2 | 2.6 | 33.0 | 90.9 |
| moon | 47.9 | 14.8 | 1.9 | 35.1 | 110.3 |
| trio | 49.1 | 12.2 | 2.0 | 29.5 | 115.6 |
| parasol | 50.1 | 8.9 | 2.2 | 27.2 | 139.3 |
| chain | 50.0 | 9.0 | 2.3 | 23.4 | 155.9 |
| petals | 50.0 | 10.3 | 2.3 | 23.9 | 181.3 |
| yin yang | 50.1 | 7.9 | 2.6 | 26.4 | 210.5 |
| **ALL** | **49.6** | 9.3 | 2.6 | 35.2 | 50.4 |

- 10,839 pictures; longer than 1/50 s: 321 (3.0 %), than 1/25 s: none. Paul's goal, 50 fps and none under 25, is met: the slowest picture is 28 fps. Expected were 4.0 % and none.
- 50.1 frames a second by the card's raster; flip and wait 8.3 ms a picture; loading took 23.2 s.
- Played by Natty, 219.4 s of film in 218.320 s (its period of 80 is 0.5 % fast); 0.1 % of the processor. Paul: "Sound and images perfect".
- The photo is not sharp: a last digit may be read wrong.
