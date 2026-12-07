#include "tiles_types.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <cbm.h>
#include "macptr.h"
uint8_t cur_tile_start = 0;
uint8_t pal_offset = 0;
Tiles _snake_tiles;
Tiles *snake_tiles = &_snake_tiles;
Tiles _border_tiles;
Tiles *border_tiles = &_border_tiles;
Tiles _item_tiles;
Tiles *item_tiles = &_item_tiles;
void reset_tiles() {
	cur_tile_start = 0;
	pal_offset = 0;
}
void upload_empty_tile() {
	size_t i = 0;
	VERA.control &= ~1;
	VERA.address = 8192 + ((cur_tile_start++) << 5);
	VERA.address_hi = 0x10;
	for (; i < 32; i++) {
		VERA.data0 = 0;
	}
}
void upload_tiles(Tiles **output, const char *filename_stem) {
	char *tile_fname;
	char *pal_fname;
	size_t stem_len;
	size_t read_bytes;
	size_t i, i2;
	size_t full_read_bytes;
	if (*output == NULL) {
		*output = (Tiles*)malloc(sizeof(Tiles));
	}
	stem_len = strlen(filename_stem);
	tile_fname = (char*)malloc(stem_len + 5);
	pal_fname = (char*)malloc(stem_len + 9);
	memcpy(tile_fname, filename_stem, stem_len + 1);
	memcpy(pal_fname, filename_stem, stem_len + 1);
	strncat(tile_fname, ".bin", stem_len + 5);
	strncat(pal_fname, ".pal.bin", stem_len + 9);
	(*output)->start_idx = cur_tile_start;
	full_read_bytes = 0;
	cbm_open(2, 8, 2, tile_fname);
	cbm_k_chkin(2);
	VERA.control &= ~1;
	VERA.address = 8192 + (cur_tile_start << 5);
	VERA.address_hi = 0x10;
	read_bytes = 1;
	while (read_bytes != 0) {
		read_bytes = cx16_k_macptr(0, false, &VERA.data0);
		full_read_bytes += read_bytes;
	}
	(*output)->len = full_read_bytes >> 5;
	cur_tile_start += (*output)->len;
	cbm_k_clrch();
	cbm_close(2);
	free(tile_fname);
	(*output)->pal_offset = ++pal_offset;
	cbm_open(2, 8, 2, pal_fname);
	cbm_k_chkin(2);
	(*output)->pal_len = cx16_k_macptr(32, true, &(*output)->pal) >> 1;
	cbm_k_clrch();
	cbm_close(2);
	free(pal_fname);
}