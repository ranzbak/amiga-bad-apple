# How a picture is drawn, and what it costs

`engine_picture(time, at, pitch)` works the picture out, `engine_run()` has the engine draw the rest of it and waits. `time` is any time in seconds from the start of the film; it may go back, for no picture needs another one.
The whole picture is drawn each time, so it does not matter what the buffer held. Only what Maggie 3D has is used: spans of a white texture, copied, with a light that changes evenly along the span.

**The buffer has to be free when `engine_picture()` begins**, not only at `engine_run()`: a crowded picture's upper rows are drawn while the lower ones are still worked out (below).

| file | what |
|---|---|
| `src/film.c` | a picture out of the file as rows of spans: for the engine or for the CPU |
| `src/film_half.c` | the same at 320x240, for AGA |
| `src/engine.c` | the spans into the engine's registers |
| `tools/honig/model.c` | the engine on the PC; from Masagin, by way of Garden |

## From outlines to spans
1. **Reading.** The picture's bits become points of 8 bytes, each in the list of the row where the piece from it to the next point begins. A code is one look into a table.
2. **Row by row.** Pieces that begin in this row become up to three *lines*: the half row at the top, the whole rows, the half row at the bottom. A line has for its row a ramp: where the grey begins to change, over how many pixels, by how much a pixel; and how far that goes sideways from row to row.
   All lines of a row are kept in order from left to right. They hardly ever change places, so that is a comparison for most.
3. A ramp is two *events*: from here on each pixel adds so much more, and from there on so much less. Between two events the grey changes evenly, however many ramps lie over each other. So that is one span.
4. Two single pixels side by side are one span, for any two greys are "even".
5. Greys below black or above white, where ramps lie over each other, are cut off at the ends of the span. The converter counts on that.

What the 68080 wants, and what it brought (simulated, 2026-12-31):
- **All of the outlines stay in the data cache.** At first the lines of all rows were worked out while reading: 76 KB for the tree at 63 s, written in one order and read in another, so that each of them was a miss of 130 clocks, twice. With the points (13 KB) kept instead, and lines only while they are in use, the tree went from 4.36 M clocks to 3.03 M.
- **Spans are drawn in parts.** 4096 of them (16 KB) at most are held; when they are full the engine draws those rows and the CPU goes on when it is done. Without that the dearest pictures wrote 80 KB of spans, for 0.8 M clocks of misses. The cost is that the CPU waits for the engine; both never work at the same time anyway, for the reason in the next section.

## The engine
A span is three writes: `$DFF254` where, `$DFF280` light and its change, `$DFF25E` how many pixels, which starts it. The span as it is in memory is already the long for `$DFF280`; its length sits in the light's low bits, where it makes less than half a grey step.
All else (texture, mode, colour) is written once for each part.

**Nothing is stored to memory while the engine works**, for each store then goes all the way there and the engine's next job waits for it. Between the first register and the last look at the status there are only reads.

The engine cuts light off to 5 and 6 bits a colour; so greys go from 3 to 253 instead of 0 to 255, which makes the cut a rounding. The light is 16 bits and goes round at the end: no span but one of two pixels may go there (`tests/broken_test.c` looks).

## 50 of 60
The film has 60 pictures a second and we show 50, each the nearest one of the film's. So every sixth is left out, and ten times a second a step is twice as long as the others.

How much that is, measured on the film (1879 pairs of pictures, 2026-12-31; how far edges go = the area that changes / the length of the edges):
- An edge goes 1.9 pixels from one picture of the film to the next in the middle, over 6.5 in the fastest tenth of the film.
- A picture of ours is up to 0.4 pictures early or late. So an edge is 0.8 pixels from where even motion would have it in the middle, and 2.6 in the fastest tenth.
- From step to step the change differs by 3 % in the film, and by 15 % in ours.

By these figures slow and middling motion hides it, and fast smooth motion (the pans, the spinning yin and yang at 209 s) may show a slight tremble at 10 Hz. **Whether the eye minds has to be judged on the board** or on another screen that runs at 50 or 100 Hz: a PC's screen at 60 Hz makes a tremble of its own out of `side50.mp4`.
If it is minded, `tools/vector.c` can mix the two pictures of the film that are nearest before it looks for outlines. The Amiga needs nothing new for it: softer edges are the same ramps, but where an edge goes more than some four pixels it would become a double image, with more ramps. Not built.
