#ifndef OPTIONS_H
#define OPTIONS_H
#include <stdint.h>
#include <stdbool.h>
#include "palette.h"
typedef struct MenuColors {
	uint8_t fg;
	uint8_t bg;
} MenuColors;
#ifndef IN_OPTIONS_C
extern MenuColors *menu_colors;
extern PaletteEntry *snake_color;
extern uint8_t music_atten;
extern uint8_t sfx_atten;
extern bool british;
extern bool lang_set;
#endif
void init_snake_color();
void init_config();
void load_config();
void save_config();
void save_snake_color();
void load_snake_color();
void update_snake_color();
#endif