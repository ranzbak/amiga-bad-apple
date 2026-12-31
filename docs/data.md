# The film as data

`build/badapple.dat` has the film as outlines: areas of one grey, and the borders between them as straight pieces. Each picture stands alone, none needs the one before it.
So `FROM` costs nothing, and a picture that comes too late need not even be unpacked.

| file | what |
|---|---|
| `tools/vector.c` | pictures to outlines |
| `tools/pack.c` | outlines to the data file |
| `src/format.h` | the numbers that writer and reader share |
| `src/film.c` | the reader: a picture as rows of spans (docs/engine.md) |

**50 pictures a second are in the file, not 60.** More are never shown, and each is the film's picture that is nearest in time. That saves a sixth of the bytes, and no picture has to be skipped.

## Which way: outlines or rows of points
Both ways of docs/design.md, on 19 pictures with the hard ones among them (tree, double images, glows, flames, petals, sparks), 2026-12-31. The bytes are estimated from the entropy of the numbers that would be stored, tables not counted; the errors are measured
against the film at 640x480.

| | bytes a picture | the film at 50/s | mean difference of 255 | off by more than 48 |
|---|---|---|---|---|
| rows of (x, grey), each packed against the row above | 1997 | 21.9 MB | 1.46 | 0.17 % |
| the same, or against the same row of the picture before, whichever is shorter | 1887 | 20.7 MB | 1.46 | 0.17 % |
| outlines, first try, pictures alone | 831 | 9.1 MB | 0.90 | 0.24 % |
| outlines, the first try with more corners | 1101 | 12.1 MB | 0.76 | 0.17 % |

The outlines take half of the bytes at a smaller error, because a straight edge is two corners however many rows it goes through, and the edge's softness follows from its slope. The picture before helps the rows by 6 % only: 96 % of the film's pictures differ from the one before.
So outlines it is, and what is below made them better still.

## From a picture to outlines (`tools/vector.c`)
1. The film as 640x480 greys.
2. A soft edge is made a hard one: a pixel in it gets the grey of the side it is nearer to. What rises evenly over more than about four pixels stays.
3. Areas: alike neighbours are put together as long as the squared error that makes is less than what their border costs in bits. So each area gets the grey that it has in the film, and a glow becomes as many steps as it is worth.
4. The borders, where the film is half way between the greys of both sides, as chains of straight pieces: the corners that make squared error plus bits the least.
5. Then with what the player really draws from them: each outline's softness (eight, from 1.5 to 55 pixels), the greys of small areas, and each corner by half pixels, as long as the error gets less; and corners that are not worth 12 bits go. A smear or a glow is a few outlines with a wide softness, so it
   has no steps.

`BITS=1500` (the default) is how many squared greys a bit must save. The whole of the exchange, on 40 pictures all over the film (measured, with an earlier state of the converter): 3000 gives 5.1 MB and a mean of 0.66; 1500 6.6 MB and 0.57; 700 9.1 MB and 0.49.
From 99 to 111 s, where the moon's glow stands still for seconds, it is 200, for there one would see the glow's steps.

**In the dark the eye sees more.** Where the film has nothing brighter than 64 within six pixels, squared errors count up to twenty times. Before, the faint rim of the moon's glow, a step of 8 of 255, had corners 100 pixels apart.
And a spark of less than 60 pixels that is alone in the dark counts five times as much, for else its few pixels are not worth an outline: the stars around the broom (18 to 25 s) were not there. The faintest of them, less than 24 brighter than the sky, still are not.

**No picture may take too long.** The converter works out what a picture will cost the Amiga, by the rows that its pieces go through and by its corners, and makes a picture that is too dear again with 1.25 times the BITS, as often as it takes:
- a picture over 2.2 M clocks (of the 2.27 M in 1/50 s) up to 3.1 times the BITS; if that does not help it stays as it was;
- a picture over 4.2 M clocks (of the 4.54 M in 1/25 s) without a limit.

## The format
Big endian. Greys go from 0 to 31, black to white.

| at | bytes | |
|---|---|---|
| 0 | 4 | `BAD1` |
| 4 | 4 | how many pictures, 50 a second |
| 8 | 4 | where the pictures' places are |
| 12 | 4 | 0 |
| 16 | 632 | the lengths of the codes, a byte each, 0: does not come up. In this order: 578 for corners (11 bits at most), 14 for starts, 32 for steps, 8 for softness (8 bits at most) |
| | 4 each | the pictures' places from the start of the file. Two that are the same have the same place |
| | | the pictures, each from a whole byte on; and 8 bytes of 0 at the end |

The codes are Huffman's: the shorter ones first, those of one length in their order, as numbers that count up from 0.

A number is its class c (0: it is 0; else it has c bits) as part of a code, and then its c - 1 lower bits.

A picture is a stream of bits, the highest first:
- 5 bits: the grey at the left edge of all rows.
- Outlines. Each one begins with a code for its **start**: 0 to 11 are the class of how much lower it begins than the last one that had such a class (the first one: than 0), then that number's lower bits, then 11 bits for x + 8; 12: it begins where the one before ended, 13: no more outlines.
  Then a code for the **step**, 1 to 31: how much brighter it is on the right of the outline (seen on the screen) where it goes down, and on the left of it where it goes up. So the direction says which side is the brighter one. Then a code for the **softness**, a row of `softs` in `src/format.h`.
- Its **corners**: a code for class across + 12 x (class down + 12 x turns), then the lower bits of across, then of down. Turns: 1: across it goes the other way than the last time it went across; 2: the same for down. That is remembered from outline to outline; a picture begins with right and down.
  Code 576 ends the outline, 577 closes it with a piece back to its start.
- x and y are in half pixels, 0 to 1280 and 0 to 960; x may be 8 less or more. What is left of the picture counts for its rows; an outline that would run along its other edges is not there.

## What it draws
The grey at a pixel is that of the left edge plus what each piece of outline adds on the way there. In each row that it goes through, a piece adds its step, evenly over so many pixels as it goes across in that row plus its softness; in a row that it goes through by half, half of the step. Pieces do not have to
know of each other: where they lie over each other their slopes add up. What gets blacker than black or whiter than white by that is cut off, by the player and in the converter's sums.

**Tints.** RGB565 has six bits of green and five of red and blue, so of two greys next to each other one looks a little green. The 32 greys of the file, drawn from 3 to 253, all fall on the ones where green has what red and blue have (within 2 of 255, calculated).
What still has a tint, (0,4,0) at the least, is the greys in between, on ramps. A wide ramp of one step, as at the rim of the moon's glow, is a band of it; without the ramp there would be an edge that is easier to see. The engine can only multiply by a colour, so it cannot take that away.

## How big and how near to the film
Counted and measured on the whole film, 2026-12-31 (`make check`, every picture, 640x480, drawn by the player's code and the model of the engine, RGB565 and all):

| | |
|---|---|
| `build/badapple.dat` | 6,391,600 bytes: 582 a picture; of the 10,973 pictures 292 are the same as the one before. The limit was 12 MB |
| mean difference | 0.47 of 255; the limit was 1.5. By part of the film from 0.04 (the end) to 1.23 (the tree) |
| pixels off by more than 48 | 0.027 %; in the worst picture 0.39 % |
| unrest | 0.05: how much our pixels change where the film stands still |
| pictures made coarser for the Amiga's sake | 1171 |

The worst pictures, all looked at beside the film:

| picture | second | mean | what is off |
|---|---|---|---|
| 6970 | 139.40 | 4.99 | a wide smear for one picture: its black is a grey of 8, and a faint spot in it is not there |
| 2805, 2806 | 56.10 | 3.51 | the girl with the crystal wings in five greys for two pictures: each flat grey is up to half a step, 4 of 255, off |
| 7607 | 152.14 | 3.30 | a smear in many greys, as nine bands |
| 735 | 14.70 | 3.02 | flat greys again |
| 7792, 4148 | 155.84, 82.96 | | the largest spots that are off by more than 48: 79 and 53 pixels, a dark edge in a double image, and a loop of a ribbon in one |
| 4552 | 91.04 | | the smoke between the two girls is made of straight-edged spots |

134 pictures are over 1.5, single ones or a few in a row, in smears and double images. Nothing that stands is missing but the faintest stars.
`FROM` costs no more than one picture and the tables: 0.05 s at most (calculated).
