/* The film's pictures for AGA by the CPU, 320x240 in bitplanes: docs/aga.md. After Garden's src/aga.h (e242b08) */
#pragma once
#include "film.h"

#ifndef DEPTH                           /* tools/planes.py tries others */
#define DEPTH 5
#endif
enum { AGA_W = 320, AGA_H = 240, AGA_CELL = 32, AGA_CELLS = AGA_W / AGA_CELL,          /* a cell: the pixels that a long of a plane shows */
	AGA_MEMORY = FILM_MEMORY + 4 * FEWSPANS, AGA_NEW = 0x100 };                     /* AGA_NEW, in was: a cell that has to be written, whatever it shows */
/* A screen's buffer. was: what each cell of it shows, row by row: the colour's number if it is only one, else a hash of its longs; so it stays in the CPU's cache, and the longs would not */
typedef struct {
	volatile u32 *plane[DEPTH]; int pitch;  /* longs from row to row */
	int longs;                              /* how many of them the last picture had to write */
	u32 was[AGA_CELLS * AGA_H];
} Buffer;
extern const u8 aga_greys[1 << DEPTH];  /* the palette. Colour 0 is black: the screen around the picture; the last one is white */

/* memory: AGA_MEMORY bytes on a multiple of 16, any memory. Gives how many pictures the film has, FILM_RATE a second; 0: dat is not the file */
int aga_open(const void *dat, u32 size, void *memory);
void aga_buffer(Buffer *b);             /* its planes and pitch are set: makes all of it black */
void aga_picture(int number, Buffer *b);        /* in any order */
