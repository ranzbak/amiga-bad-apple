/* src/film.c for 320x240: film_open_half(), film_picture_half() */
#define HALF 1
#define film_open film_open_half
#define film_picture film_picture_half
#define film_counts film_counts_half
#include "film.c"
