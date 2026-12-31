/* The film's pictures by the Honig 3D engine of the board (compatible with Apollo's Maggie 3D): docs/engine.md */
#pragma once
#include "film.h"

/* A card with RGB565 cuts off the low bits, and the highest grey of the fewer bits is white. So half a step is added to black, and less and less above it */
enum { BLACK = 3 << 8, WHITE = 253 << 8 };

enum { ENGINE_MEMORY = FILM_MEMORY + 4 * FEWSPANS + 1024, ENGINE_TEXTURE = 512 };
/* memory: ENGINE_MEMORY bytes on a multiple of 16, any memory. texture: ENGINE_TEXTURE bytes on a multiple of 64 that the engine sees. dat stays where it is as long as the film runs.
   Gives how many pictures the film has, FILM_RATE a second; 0: dat is not the file */
int engine_open(const void *dat, u32 size, void *memory, void *texture);
/* Works out the picture that is nearest to this time, in seconds, for a card with RGB565; at: as the engine sees it. In any order, and none needs the one before it. A crowded picture is drawn in parts, all but the
   last one here: so the buffer at at must be free by now */
void engine_picture(float time, u32 at, int pitch);
int engine_run(void);                   /* draws the rest: then all pixels are new. 0: the engine did not end. While it works nothing is written but its registers */

#ifdef HOST                             /* the engine is tools/honig/model.c: it sees SEEN_BYTES at seen_mem */
extern u8 *seen_mem;
extern float engine_clocks; extern int engine_spans, engine_pixels;     /* of the last picture, by CardCost's figures */
extern int engine_idle;                 /* set: all is counted, but nothing drawn */
enum { SEEN_AT = 0x40000000, SEEN_BYTES = 2 << 20 };
#define SEES(p) (SEEN_AT + (u32)((const u8 *)(p) - seen_mem))
#else
#define SEES(p) ((u32)(p))
#endif
