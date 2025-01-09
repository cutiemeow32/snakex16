#include "font.h"
#include <cx16.h>
#include <cbm.h>
#include <stdbool.h>
#include <stddef.h>
#include "macptr.h"
#include <conio.h>
void upload_font() {
	size_t filesize = 0;
	size_t read = 0;
	cbm_open(2, 8, 2, "font.bin");
	cbm_k_chkin(2);
	VERA.control &= ~1;
	VERA.address = 0xF000 + (TL_BORDER << 3);
	VERA.address_hi = 0x11;
	while ((read = cx16_k_macptr(0, false, &VERA.data0)) != 0) {
		filesize += read;
	}
	cbm_k_clrch();
	cbm_close(2);
	cbm_open(2, 8, 2, "slider.bin");
	cbm_k_chkin(2);
	while ((read = cx16_k_macptr(0, false, &VERA.data0)) != 0) {
		filesize += read;
	}
	cbm_k_clrch();
	cbm_close(2);
}
void draw_raw_char(char chr, uint8_t fg, uint8_t bg) {
	uint8_t w, h, x, y;
	x = wherex();
	y = wherey();
	w = 32 << ((VERA.layer1.config >> 4) & 0b11);
	h = 32 << ((VERA.layer1.config >> 6) & 0b11);
	VERA.control &= ~1;
	VERA.address = 0xB000 + ((((uint16_t)y * (uint16_t)w) + (uint16_t)x) * 2);
	VERA.address_hi = 0x11;
	VERA.data0 = chr;
	VERA.data0 = (fg & 0xF) | ((bg & 0xF) << 4);
	x++;
	if (x > w) {
		x = 0;
		y++;
	}
	gotoxy(x, y);
}