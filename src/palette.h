#ifndef PALETTE_H
#define PALETTE_H
#include <stdint.h>
typedef struct PaletteEntry {
	uint8_t r;
	uint8_t g;
	uint8_t b;
} PaletteEntry;
void set_palette_entry(uint8_t idx, uint8_t r, uint8_t g, uint8_t b);
#endif