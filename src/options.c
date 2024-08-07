#include "options.h"
#include <stdlib.h>
#include <cbm.h>
#include <stdbool.h>
#include "macptr.h"
void init_snake_color() {
	snake_color = (PaletteEntry*)malloc(sizeof(PaletteEntry));
	snake_color->r = 0x44;
	snake_color->g = 0xFF;
	snake_color->b = 0x44;
}
void load_snake_color() {
	cx16_k_macptr(3, false, &snake_color);
}
void save_snake_color() {
	cbm_k_chrout(snake_color->r);
	cbm_k_chrout(snake_color->g);
	cbm_k_chrout(snake_color->b);
}
void update_snake_color() {

}