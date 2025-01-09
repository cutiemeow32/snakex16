#include "sprites.h"
#include "sin.h"
#include <stdio.h>
extern bool composite;
static uint8_t pal_offset;
size_t tilecount = 0;
size_t slider_tilecount = 0;
void load_sprites() {
	size_t filesize = 0;
	size_t read = 0;
	size_t i = 0;
	size_t j = 0;
	size_t j2 = 0;
	size_t k = 0;
	cbm_open(2, 8, 2, "title.bin");
	cbm_k_chkin(2);
	RAM_BANK = 5;
	while ((read = cx16_k_macptr(0, true, BANK_RAM+filesize)) != 0) {
		filesize += read;
	}
	tilecount = filesize >> 6;
	for (; i < tilecount; i++) {
		j = i << 5;
		j2 = (i + tilecount) << 5;
		VERA.control &= ~1;
		VERA.address = 0x3000 + (j << 1);
		VERA.address_hi = 0x11;
		for (k = 0; k < 32; k++) {
			VERA.data0 = BANK_RAM[j+k];
		}
		for (k = 0; k < 32; k++) {
			VERA.data0 = BANK_RAM[j2+k];
		}
	}
	cbm_k_clrch();
	cbm_close(2);
	cbm_open(2, 8, 2, "slidernub.bin");
	cbm_k_chkin(2);
	RAM_BANK = 5;
	while ((read = cx16_k_macptr(0, true, BANK_RAM+filesize)) != 0) {
		filesize += read;
	}
	slider_tilecount = tilecount << 1;
	slider_tilecount += filesize >> 5;
	for (i <<= 1; i < slider_tilecount; i++) {
		j = i << 5;
		VERA.control &= ~1;
		VERA.address = 0x3000 + (j << 1);
		VERA.address_hi = 0x11;
		for (k = 0; k < 32; k++) {
			VERA.data0 = BANK_RAM[j+k];
		}
	}
	cbm_k_clrch();
	cbm_close(2);
}
void setup_title() {
	uint16_t addr;
	uint16_t x, y;
	uint16_t base_y;
	size_t i, j;
	base_y = 316;
	VERA.control &= ~1;
	VERA.address = 0xFC00;
	VERA.address_hi = 0x11;
	for (i = 0; i < tilecount; i++) {
		addr = 0x3000 + (i << 6);
		VERA.data0 = addr >> 5;
		VERA.data0 = (addr >> 13 & 0xF) | 0x8;
		x = i % tilecount;
		y = i - x;
		x <<= 3;
		y += base_y;
		VERA.data0 = x & 0xFF;
		VERA.data0 = (x >> 8) & 0b11;
		VERA.data0 = y & 0xFF;
		VERA.data0 = (y >> 8) & 0b11;
		VERA.data0 = 0b1100;
		VERA.data0 = 0x08 | 0b01000000;
	}
}
void show_title() {
	size_t i = 0;
	vera_sprites_enable(true);
	VERA.control &= ~1;
	VERA.address = 0xFC06;
	VERA.address_hi = 0x41;
	for (; i < tilecount; i++) {
		VERA.data0 = 0b1100;
	}
}
void hide_title() {
	size_t i = 0;
	VERA.control &= ~1;
	VERA.address = 0xFC06;
	VERA.address_hi = 0x41;
	for (; i < tilecount; i++) {
		VERA.data0 = 0;
	}
}
void update_title(uint8_t clock, uint16_t base_x) {
	size_t i = 0;
	uint8_t offset = 0;
	uint16_t base_y = composite ? 16 : 6;
	uint16_t x = 0, y = 0;
	offset = sin(clock-64) / (255 / 24);
	base_y += offset;
	for (;i < tilecount; i++) {
		VERA.control &= ~1;
		VERA.address = 0xFC00 + (i << 3) + 2;
		VERA.address_hi = 0x11;
		x = i % tilecount;
		y = i - x;
		x <<= 3;
		x += base_x;
		y += base_y;
		VERA.data0 = x & 0xFF;
		VERA.data0 = (x >> 8) & 0b11;
		VERA.data0 = y & 0xFF;
		VERA.data0 = (y >> 8) & 0b11;
	}
}
static size_t max_id = 0;
void clear_slider_tracks() {
	size_t i;
	for (i = 0; i < max_id; i++) {
		VERA.control &= ~1;
		VERA.address = 0xFC06 + ((tilecount + i) << 3);
		VERA.address_hi = 0x41;
		VERA.data0 = 0;
	}
	max_id = 0;
}
void slider_track(uint8_t id, uint16_t x, uint16_t y) {
	uint16_t addr = 0x3000 + ((slider_tilecount - 1) << 5);
	if (id >= max_id) max_id = id + 1;
	VERA.control &= ~1;
	VERA.address = 0xFC00 + ((tilecount + id) << 3);
	VERA.address_hi = 0x11;
	VERA.data0 = addr >> 5;
	VERA.data0 = (addr >> 13 & 0xF) | 0x8;
	VERA.data0 = x & 0xFF;
	VERA.data0 = (x >> 8) & 0b11;
	VERA.data0 = y & 0xFF;
	VERA.data0 = (y >> 8) & 0b11;
	VERA.data0 = 0b1100;
	VERA.data0 = 0x08;
}