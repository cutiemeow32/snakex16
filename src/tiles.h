#ifndef TILES_H
#define TILES_H
#include <stdint.h>
#include "tiles_types.h"
extern Tiles *snake_tiles;
extern Tiles *border_tiles;
extern Tiles *item_tiles;
void upload_empty_tile();
void upload_tiles(Tiles **output, const char *filename_stem);
void reset_tiles();
#endif