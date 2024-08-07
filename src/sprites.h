#ifndef SPRITES_H
#define SPRITES_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "macptr.h"
#include <cbm.h>
void load_sprites();
void setup_title();
void update_title(uint8_t clock, uint16_t base_x);
void show_title();
void hide_title();
#endif