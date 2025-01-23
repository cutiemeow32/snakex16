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
void clear_slider_tracks();
void slider_track(uint8_t id, uint16_t x, uint16_t y);
void setup_focus();
void set_focus(uint16_t x, uint16_t y);
void clear_focus();
#endif