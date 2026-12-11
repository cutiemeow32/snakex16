#define IN_OPTIONS_C
#include "options.h"
#include <stdlib.h>
#include <cbm.h>
#include <string.h>
#include <stdbool.h>
#include "macptr.h"
#include "tiles.h"
#include "lang.h"
#define CONFIG_VERSION 1
MenuColors *menu_colors;
PaletteEntry _snake_colour;
PaletteEntry *snake_color = &_snake_colour;
uint8_t music_atten;
uint8_t sfx_atten;
bool lang_set = false;
#ifdef BRITISH
#define BRITISH_DEFAULT true
#else
#define BRITISH_DEFAULT false
#endif
bool british = BRITISH_DEFAULT;

void init_snake_color()
{
	snake_color->r = 0x04;
	snake_color->g = 0x0F;
	snake_color->b = 0x04;
}
void init_config() {
	init_snake_color();
	music_atten = sfx_atten = 0xFF;
	british = BRITISH_DEFAULT;
	lang_set = false;
}
#define CONFIG_MAGIC "SNAKE"
void load_config() {
	uint8_t version;
	uint8_t hdr[5];
	cbm_open(2, 8, 2, "config.snake,p,r");
	cbm_read(2, hdr, 5);
	if (memcmp(hdr, CONFIG_MAGIC, 5)) return;
	cbm_k_chkin(2);
	version = cbm_k_chrin();
	if (version > CONFIG_VERSION) {
		return; // Config not valid or different version.
	}
	music_atten = cbm_k_chrin();
	sfx_atten = cbm_k_chrin();
	snake_color->r = cbm_k_chrin();
	snake_color->g = cbm_k_chrin();
	snake_color->b = cbm_k_chrin();
	if (version > 0) {
		british = cbm_k_chrin();
		lang_set = true;
	} else {
		british = BRITISH_DEFAULT;
	}
	cbm_k_clrch();
	cbm_close(2);
	loadlang(british);
}
void save_config() {
	const char *hdr = CONFIG_MAGIC;
	cbm_open(2, 8, 2, "@:config.snake,p,w");
	cbm_k_ckout(2);
	while (*hdr) {
		cbm_k_chrout(*(hdr++));
	}
	cbm_k_chrout(CONFIG_VERSION);
	cbm_k_chrout(music_atten);
	cbm_k_chrout(sfx_atten);
	cbm_k_chrout(snake_color->r);
	cbm_k_chrout(snake_color->g);
	cbm_k_chrout(snake_color->b);
	cbm_k_chrout(british ? 1 : 0);
	cbm_k_clrch();
	cbm_close(2);
	lang_set = true;
}
void update_snake_color() {
	uint8_t snake_color16[2];
	size_t i;
	snake_color16[0] = (snake_color->b & 0xF) | (snake_color->g << 4);
	snake_color16[1] = snake_color->r & 0xF;
	for (i = 0; i < 2; i++) {
		snake_tiles->pal[i+4] = snake_color16[i];
	}
}