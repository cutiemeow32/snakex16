#ifndef OPTIONS_H
#define OPTIONS_H
#include <stdint.h>
#include "palette.h"
typedef struct MenuColors {
	uint8_t fg;
	uint8_t bg;
} MenuColors;
MenuColors *menu_colors;
PaletteEntry *snake_color;
void init_snake_color();
void save_snake_color();
void load_snake_color();
void update_snake_color();
#endif