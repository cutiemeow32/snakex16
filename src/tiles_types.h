#ifndef TILES_TYPES_H
#define TILES_TYPES_H
#include <stdint.h>
typedef struct Tiles {
	uint8_t start_idx;
	uint8_t len;
	uint8_t pal_offset;
	uint8_t pal[32];
	uint8_t pal_len;
} Tiles;
#endif