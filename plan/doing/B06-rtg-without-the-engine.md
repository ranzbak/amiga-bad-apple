# B06 RTG without the engine

**Goal:** `NOHONIG`, and by itself where there is no engine: the CPU writes the rows to the card, only what changed since this buffer's last picture. Needs B02, B03. Garden's E04 needs the same: make it so that it can be taken.

**Acceptance:** the engine's pictures but for rounding; simulated clocks; 25 pictures a second or more; if not, what is in the way (then AMMX).

## 2026-12-31
- `src/cpu.c`, 5 KB: works out the spans as for the engine and writes only what changed since this buffer's last picture. Only pieces of one grey of 32 pixels or more are remembered, 30 KB a buffer. Keeping all spans was built first and was slower. How and why: docs/cpu.md, with what Garden's E04 can take. `film.c` and `film.h` are as they were.
- `NOHONIG`, or by itself where `$DFF3EA` is not the engine's.
- **The same pixels as the engine's model, no rounding between them:** all 10,974 pictures on the PC (`build/cpu_test ... 6`), with jumps, repeated and skipped pictures and rows drawn over; the 68k code in Unicorn for 28 of them. `make test` 1:05.
- **Speed, simulated and fitted, times 1.22:** half of the pictures under 1.70 M clocks, 95 % under 3.94 M; 71.9 % within 1/50 s, 96.9 % within 1/25 s. **So the goal of 25 a second is missed for 6.8 s in all (14 a second at 98.2 s, the least)**, tree, moon and others: working out 20,000 spans takes half of it there. Proposed: a leaner conversion of those pictures. AMMX brings nothing.
- **Emulator:** the whole film with `NOHONIG`: to the end, 10,514 pictures, 47.9 a second (says nothing of the board). 187 pictures of the screen are those of the model: 1.2 of 255 off on average at worst, from the scaling, no pixel over 100. Without the engine's number (a changed copy of the program) it draws with the CPU by itself. With 16 MB of memory it ends with a message; after that nearly all memory is back.
- Found, not new and not changed: each run leaves 64 KB of fast memory taken where AHI is there and has only Paula (`ahi_open()`; also with the engine). With `PAULA` nothing is lost. Whether AHI itself or our calls keep it is not looked into.
- Not checked: the board. No clocks measured there, and whether the picture tears.
