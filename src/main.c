#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <conio.h>
#include <stdio.h>
#include <cx16.h>
#include <string.h>
#include <cbm.h>
#include <time.h>
#include "sprites.h"
#include "macptr.h"
#include "input.h"
#include "audio.h"
#include "font.h"
#include "smc.h"
#include "options.h"
#include "lang.h"
#include "tiles.h"
#include "font.h"
#include <version.h>
#define SNAKE_BANK 2
#define BOARD_BANK 1
#define SOUND_BANK 3
uint8_t slider_track_id = 0;
uint8_t slider_nub_pal[32];
uint8_t slider_nub_len;
extern void set_vsync_isr();
extern void clear_vsync_isr();
extern bool get_vsync_count();
uint8_t BORDER_X1, BORDER_X2, BORDER_Y1, BORDER_Y2;
uint8_t PLAYFIELD_START_X, PLAYFIELD_END_X, PLAYFIELD_START_Y, PLAYFIELD_END_Y;
bool composite = false;
uint16_t title_x = 0;
uint16_t title_x_in_menu = ((320>>1)-(64>>1));
uint16_t title_x_outside_menu;
void update_composite() {
	VERA.control = 0;
	composite = (VERA.display.video & 0b11) == 2;
	BORDER_X1 = (10 + (composite ? 3 : 0));
	BORDER_X2 = (39 - (composite ? 3 : 0));
	BORDER_Y1 = (0 + (composite ? 2 : 0));
	BORDER_Y2 = (29 - (composite ? 2 : 0));
	title_x_outside_menu = (((BORDER_X1)<<2)-(64>>1))+(composite ? (3<<2) : 0);
	PLAYFIELD_START_X = (BORDER_X1+1);
	PLAYFIELD_END_X = (BORDER_X2-1);
	PLAYFIELD_START_Y = (BORDER_Y1+1);
	PLAYFIELD_END_Y = (BORDER_Y2-1);
}
uint16_t target_title_x = 0;
static bool restarted = false, done = false;
struct SnakeData;
uint8_t l0_palette[32];
uint8_t l1_palette[32];
uint32_t score;
union {
   uint32_t num;
   uint8_t arr[4];
} high_score;
typedef struct SnakeData {
	uint16_t x;
	uint16_t y;
	size_t i;
} SnakeData;
void do_save();
void do_load();
void upload_vera_blob(bool bank, uint16_t address, const char *filename) {
	cbm_open(2, 8, 2, filename);
	cbm_k_chkin(2);
	VERA.control &= ~1;
	VERA.address = address;
	VERA.address_hi = (bank ? 1 : 0) | 0x10;
	while (cx16_k_macptr(0, false, &VERA.data0));
	cbm_k_clrch();
	cbm_close(2);
}
uint8_t increase_brightness(uint8_t channel_nibble, uint8_t byte_to_add) {
	uint16_t possibility;
	channel_nibble &= 0xF;
	possibility = (((uint16_t)(channel_nibble) + (byte_to_add >> 4)));
	if (possibility > 0xF) {
		return 0xF;
	}
	return possibility & 0xF;
}
void bulk_brighten_palette(uint8_t brightness, uint8_t start, uint8_t len, uint8_t *original_values) {
	size_t i;
	size_t i2;
	uint8_t r, g, b;
	VERA.control &= ~1;
	VERA.address = 0xFA00 + (start << 1);
	VERA.address_hi = 0x11;
	for (i = 0, i2 = 0; i < len; i++) {
		b = original_values[i2++];
		g = b >> 4;
		b &= 0xF;
		r = original_values[i2++] & 0xF;
		r = increase_brightness(r, brightness);
		g = increase_brightness(g, brightness);
		b = increase_brightness(b, brightness);
		VERA.data0 = b | (g << 4);
		VERA.data0 = r;
	}
}
void animate_l0_palette(uint8_t brightness) {
	bulk_brighten_palette(brightness, snake_tiles->pal_offset << 4, snake_tiles->pal_len, snake_tiles->pal);
	bulk_brighten_palette(brightness, border_tiles->pal_offset << 4, border_tiles->pal_len, border_tiles->pal);
	bulk_brighten_palette(brightness, item_tiles->pal_offset << 4, item_tiles->pal_len, item_tiles->pal);
}
void animate_l1_palette(uint8_t brightness) {
	bulk_brighten_palette(brightness, 1, 0x0F, l1_palette);
	bulk_brighten_palette(brightness, 0x90, slider_nub_len, slider_nub_pal);
}
void save_l1_palette() {
	size_t i = 0;
	VERA.control &= ~1;
	VERA.address = 0xFA02;
	VERA.address_hi = 0x11;
	for (; i < 30; i++) {
		l1_palette[i] = VERA.data0;
	}
	animate_l1_palette(0);
}
typedef enum CellType {
	CellEmpty = 0,
	CellSnake = 1,
	CellApple = 2,
	CellPoison = 4,
	CellBorder = 8
} CellType;
typedef struct SnakeData SnakeData;
SnakeData *snake_head = (void*)BANK_RAM;
SnakeData *snake_tail = (void*)BANK_RAM;
uint16_t old_snake_tail_x = 0;
uint16_t old_snake_tail_y = 0;
size_t snake_length;
bool snake_size_increasing = false;
SnakeData *next_snake_data(SnakeData *input) {
	size_t i;
	RAM_BANK = SNAKE_BANK;
	i = input->i + 1;
	if (i >= snake_length) {
		return NULL;
	} else {
		return &snake_head[i];
	}
}
SnakeData *prev_snake_data(SnakeData *input) {
	size_t i;
	RAM_BANK = SNAKE_BANK;
	i = input->i;
	i--;
	if (i >= snake_length) {
		return NULL;
	} else {
		return &snake_head[i];
	}
}
typedef enum Direction {
	DirNorth = 1,
	DirSouth = -1,
	DirEast = 2,
	DirWest = -2,
} Direction;
Direction SnakeDirection = DirSouth;
Direction MoveDirection = DirSouth;
int dir_x(Direction dir) {
	switch (dir) {
		case DirEast:
			return 1;
		case DirWest:
			return -1;
		default:
			return 0;
	}
}
int dir_y(Direction dir) {
	switch (dir) {
		case DirSouth:
			return 1;
		case DirNorth:
			return -1;
		default:
			return 0;
	}
}
char cell_type_to_id(CellType type) {
	switch (type) {
		case CellApple:
			return item_tiles->start_idx + 1;
		case CellPoison:
			return item_tiles->start_idx + 2;
		default:
			return item_tiles->start_idx;
	}
}
size_t get_board_idx(uint16_t x, uint16_t y) {
	return (y << 6) | x;
}
void clear_cell(uint16_t x, uint16_t y) {
	RAM_BANK = BOARD_BANK;
	BANK_RAM[get_board_idx(x, y)] = CellEmpty;
}
CellType get_cell(uint16_t x, uint16_t y) {
	RAM_BANK = BOARD_BANK;
	return (CellType)BANK_RAM[get_board_idx(x, y)];
}
void set_cell(uint16_t x, uint16_t y, CellType type) {
	uint16_t idx;
	RAM_BANK = BOARD_BANK;
	idx = get_board_idx(x, y);
	BANK_RAM[idx] |= type;
}

void update_menu_idx(InputAction actions, size_t max, size_t *idx) {
	if (actions & Up) {
		if ((*idx) > 0) {
			(*idx)--;
			play_menu_move();
		} else {
			play_fail_move();
		}
	}
	if (actions & Down) {
		if ((*idx) < max) {
			(*idx)++;
			play_menu_move();
		} else {
			play_fail_move();
		}
	}
}
void init_layer0() {
	size_t i;
	size_t bytes_read = 0;
	VERA.layer0.config = 0b01010010;
	VERA.layer0.mapbase = 0;
	VERA.layer0.tilebase = 0b10000;
	VERA.layer0.hscroll = 0;
	VERA.layer0.vscroll = 0;
	reset_tiles();
	upload_empty_tile();
	upload_tiles(&snake_tiles, "snake");
	upload_tiles(&item_tiles, "items");
	upload_tiles(&border_tiles, "border");
	upload_vera_blob(1, 0xFB00, "title.pal.bin");
	cbm_open(2, 8, 2, "slidernub.pal.bin");
	cbm_k_chkin(2);
	i = 0;
	do {
		bytes_read = cx16_k_macptr(32 - i, true, (slider_nub_pal + i));
		i += bytes_read;
	} while (i < 32 && bytes_read != 0);
	cbm_k_clrch();
	cbm_close(2);
	slider_nub_len = i >> 1;
	VERA.control &= ~1;
	VERA.address = 0;
	VERA.address_hi = 0x10;
	for (i = 0; i < 2048; i++) {
		VERA.data0 = 0;
		VERA.data0 = 0x10;
	}
	update_snake_color();
}
void draw_cell(uint16_t x, uint16_t y, uint8_t idx, uint8_t palid, bool hflip, bool vflip) {
	if (x > 64 || y > 64) {
		return;
	}
	VERA.control &= ~1;
	VERA.address = ((y << 6) + x) << 1;
	VERA.address_hi = 0x10;
	VERA.data0 = idx;
	VERA.data0 = (vflip ? 0x8 : 0) | (hflip ? 0x4 : 0) | palid << 4;
}
void border_cell(uint16_t x, uint16_t y, uint16_t idx, bool hflip, bool vflip) {
	set_cell(x, y, CellBorder);
	draw_cell(x, y, idx, border_tiles->pal_offset, hflip, vflip);
}
void draw_border() {
	uint16_t x, y;
	border_cell(BORDER_X1, BORDER_Y1, border_tiles->start_idx, false, false);
	border_cell(BORDER_X2, BORDER_Y1, border_tiles->start_idx, true, false);
	border_cell(BORDER_X1, BORDER_Y2, border_tiles->start_idx, false, true);
	border_cell(BORDER_X2, BORDER_Y2, border_tiles->start_idx, true, true);
	for (y = BORDER_Y1+1; y < BORDER_Y2; y++) {
		border_cell(BORDER_X1, y, border_tiles->start_idx + 5, true, false);
		border_cell(BORDER_X2, y, border_tiles->start_idx + 5, false, false);
	}
	for (x = BORDER_X1+1; x < BORDER_X2; x++) {
		border_cell(x, BORDER_Y1, border_tiles->start_idx + 4, false, false);
		border_cell(x, BORDER_Y2, border_tiles->start_idx + 4, false, true);
	}
}
int8_t signdiff(uint16_t a, uint16_t b) {
	return a > b ? 1 : a == b ? 0 : -1;
}
void redraw_snake() {
	SnakeData *data;
	SnakeData *next_data;
	SnakeData *prev_data;
	int32_t xDir;
	int32_t yDir;
	int32_t prevXDir;
	int32_t prevYDir;
	prev_data = NULL;
	RAM_BANK = SNAKE_BANK;
	data = snake_head;
	next_data = next_snake_data(data);
	xDir = signdiff(next_data->x, data->x);
	yDir = signdiff(next_data->y, data->y);
	draw_cell(data->x, data->y, snake_tiles->start_idx + (yDir != 0 ? 1 : 0), snake_tiles->pal_offset, xDir < 0, yDir < 0);
	prev_data = data;
	data = next_data;
	next_data = next_snake_data(data);
	prevXDir = signdiff(prev_data->x, data->x);
	prevYDir = signdiff(prev_data->y, data->y);
	xDir = signdiff(data->x, next_data->x);
	yDir = signdiff(data->y, next_data->y);
	if (xDir != 0 && prevXDir != 0) {
		draw_cell(data->x, data->y, snake_tiles->start_idx + 4, snake_tiles->pal_offset, false, false);
	} else if (yDir != 0 && prevYDir != 0) {
		draw_cell(data->x, data->y, snake_tiles->start_idx + 3, snake_tiles->pal_offset, false, false);
	} else {
		draw_cell(data->x, data->y, snake_tiles->start_idx + 2, snake_tiles->pal_offset, xDir > 0 || prevXDir < 0, yDir < 0 || prevYDir > 0);
	}
	next_data = snake_tail;
	data = prev_snake_data(next_data);
	prev_data = prev_snake_data(data);
	xDir = signdiff(data->x, next_data->x);
	yDir = signdiff(data->y, next_data->y);
	prev_data = data;
	data = next_data;
	next_data = next_snake_data(data);
	draw_cell(data->x, data->y, snake_tiles->start_idx + (xDir == 0 ? 5 : 6), snake_tiles->pal_offset, xDir < 0, yDir > 0);
}
void draw_snake() {
	SnakeData *data;
	SnakeData *next_data;
	SnakeData *prev_data;
	int32_t xDir;
	int32_t yDir;
	int32_t prevXDir;
	int32_t prevYDir;
	prev_data = NULL;
	RAM_BANK = SNAKE_BANK;
	data = snake_head;
	next_data = next_snake_data(data);
	xDir = signdiff(next_data->x, data->x);
	yDir = signdiff(next_data->y, data->y);
	draw_cell(data->x, data->y, snake_tiles->start_idx + (yDir != 0 ? 1 : 0), snake_tiles->pal_offset, xDir < 0, yDir < 0);
	prev_data = data;
	data = next_data;
	next_data = next_snake_data(data);
	while (next_data != NULL) {
		prevXDir = signdiff(prev_data->x, data->x);
		prevYDir = signdiff(prev_data->y, data->y);
		xDir = signdiff(data->x, next_data->x);
		yDir = signdiff(data->y, next_data->y);
		if (xDir != 0 && prevXDir != 0) {
			draw_cell(data->x, data->y, snake_tiles->start_idx + 4, snake_tiles->pal_offset, false, false);
		} else if (yDir != 0 && prevYDir != 0) {
			draw_cell(data->x, data->y, snake_tiles->start_idx + 3, snake_tiles->pal_offset, false, false);
		} else {
			draw_cell(data->x, data->y, snake_tiles->start_idx + 2, snake_tiles->pal_offset, xDir > 0 || prevXDir < 0, yDir < 0 || prevYDir > 0);
		}
		prev_data = data;
		data = next_data;
		next_data = next_snake_data(data);
	}
	draw_cell(data->x, data->y, snake_tiles->start_idx + (xDir == 0 ? 5 : 6), snake_tiles->pal_offset, xDir < 0, yDir > 0);
}
int apple_x;
int apple_y;
int poison_x;
int poison_y;
void generate_random_cell(CellType cell, int *outx, int *outy) {
	uint16_t id;
	int x, y;
	id = cell_type_to_id(cell);
	do {
		x = rand();
		x %= PLAYFIELD_END_X - PLAYFIELD_START_X;
		x += PLAYFIELD_START_X;
		y = rand();
		y %= PLAYFIELD_END_Y - PLAYFIELD_START_Y;
		y += PLAYFIELD_START_Y;
	} while (get_cell(x, y) != CellEmpty);
	*outx = x;
	*outy = y;
	set_cell(x, y, cell);
	draw_cell(x, y, id, item_tiles->pal_offset, false, false);
}
bool apple_visible() {
	return apple_x != -1 && apple_y != -1;
}
bool poison_visible() {
	return poison_x != -1 && poison_y != -1;
}
bool poison_should_exist() {
	return snake_length > 8;
}
bool apple_should_exist() {
	size_t playfield_len_x = PLAYFIELD_END_X - PLAYFIELD_START_X;
	size_t playfield_len_y = PLAYFIELD_END_Y - PLAYFIELD_START_Y;
	size_t playfield_area = playfield_len_x * playfield_len_y;
	return snake_length < playfield_area - 8;
}
void draw_apple() {
	if (apple_visible()) {
		draw_cell(apple_x, apple_y, cell_type_to_id(CellApple), item_tiles->pal_offset, false, false);
	}
}
void draw_poison() {
	if (poison_visible()) {
		draw_cell(poison_x, poison_y, cell_type_to_id(CellPoison), item_tiles->pal_offset, false, false);
	}
}
void make_poison();
void make_apple() {
	size_t playfield_len_x = PLAYFIELD_END_X - PLAYFIELD_START_X;
	size_t playfield_len_y = PLAYFIELD_END_Y - PLAYFIELD_START_Y;
	size_t playfield_area = playfield_len_x * playfield_len_y;
	if (get_cell(apple_x, apple_y) == CellApple) {
		clear_cell(apple_x, apple_y);
		draw_cell(apple_x, apple_y, 0, 0, false, false);
	}
	if (apple_should_exist()) {
		generate_random_cell(CellApple, &apple_x, &apple_y);
	} else {
		apple_x = apple_y = -1;
	}
	if (poison_visible() != poison_should_exist()) {
		make_poison();
	}
}
void make_poison() {
	size_t playfield_len_x = PLAYFIELD_END_X - PLAYFIELD_START_X;
	size_t playfield_len_y = PLAYFIELD_END_Y - PLAYFIELD_START_Y;
	size_t playfield_area = playfield_len_x * playfield_len_y;
	if (get_cell(poison_x, poison_y) == CellPoison) {
		clear_cell(poison_x, poison_y);
		draw_cell(poison_x, poison_y, 0, 0, false, false);
	}
	if (snake_length > 16) {
		generate_random_cell(CellPoison, &poison_x, &poison_y);
	} else {
		poison_x = poison_y = -1;
	}
	if (apple_visible() != apple_should_exist()) {
		make_apple();
	}
}
void decrease_length() {
	SnakeData *old_data;
	RAM_BANK = SNAKE_BANK;
	old_data = &snake_head[--snake_length];
	old_data->x = old_data->y = old_data->i = 0xFFFF;
	snake_tail = &snake_head[snake_length - 1];
}
void increase_length(uint16_t x, uint16_t y) {
	SnakeData *new_data;
	RAM_BANK = SNAKE_BANK;
	new_data = &snake_head[snake_length];
	new_data->x = x;
	new_data->y = y;
	new_data->i = snake_length++;
	snake_tail = new_data;
}
bool move_snake(Direction dir) {
	int x, y;
	uint16_t oldx, oldy, newx, newy;
	SnakeData *data;
	CellType cell;
	SnakeDirection = dir;
	x = dir_x(dir);
	y = dir_y(dir);
	RAM_BANK = SNAKE_BANK;
	data = snake_head;
	oldx = snake_head->x;
	oldy = snake_head->y;
	data->x += x;
	data->y += y;
	cell = get_cell(data->x, data->y);
	RAM_BANK = SNAKE_BANK;
	if (cell == CellSnake) {
		if (data->x != snake_tail->x || data->y != snake_tail->y) {
			return false;
		}
	} else if (cell == CellBorder)
	{
		return false;
	}
	else if (cell == CellPoison)
	{
		clear_cell(snake_tail->x, snake_tail->y);
		RAM_BANK = SNAKE_BANK;
		draw_cell(snake_tail->x, snake_tail->y, 0, 0, false, false);
		RAM_BANK = SNAKE_BANK;
		decrease_length();
		make_poison();
		play_drink_poison();
	}
	RAM_BANK = SNAKE_BANK;
	if (cell != CellApple && cell != CellSnake) {
		clear_cell(snake_tail->x, snake_tail->y);
		RAM_BANK = SNAKE_BANK;
		draw_cell(snake_tail->x, snake_tail->y, 0, 0, false, false);
	}
	set_cell(data->x, data->y, CellSnake);
	RAM_BANK = SNAKE_BANK;
	data = next_snake_data(data);
	while (data != NULL) {
		newx = oldx;
		newy = oldy;
		oldx = data->x;
		oldy = data->y;
		data->x = newx;
		data->y = newy;
		data = next_snake_data(data);
	}
	if (cell == CellApple) {
		increase_length(oldx, oldy);
		make_apple();
		play_eat_apple();
	}
	return true;
}
void free_snake_idx(size_t i) {
	SnakeData *old_data;
	RAM_BANK = SNAKE_BANK;
	old_data = &snake_head[i];
	old_data->x = old_data->y = old_data->i = 0xFFFF;
}
void set_bank(uint8_t bank, uint8_t data) {
	RAM_BANK = bank;
	memset(BANK_RAM, data, 8192);
}
void draw_game_text() {
	gotoxy(composite ? 3 : 0, composite ? 7 : 6);
	textcolor(6);
	bgcolor(0);
	printf("Score:\n");
	if (composite) gotox(3);
	printf("%10lu\n", score);
	if (composite) gotox(3);
	printf("High:\n");
	if (composite) gotox(3);
	printf("%10lu\n", high_score.num);
}
void redraw_game() {
	uint16_t x, y;
	for (x = PLAYFIELD_START_X; x < PLAYFIELD_END_X; x++)
	for (y = PLAYFIELD_START_Y; y < PLAYFIELD_END_Y; y++) {
		draw_cell(x, y, 0, 0, false, false);
	}
	draw_border();
	draw_apple();
	draw_poison();
	draw_snake();
}
void reset() {
	uint16_t x, y;
	init_layer0();
	poison_x = poison_y = apple_x = apple_y = -1;
	snake_length = score = 0;
	snake_head = snake_tail = (void*)BANK_RAM;
	SnakeDirection = DirSouth;
	MoveDirection = DirSouth;
	set_bank(SNAKE_BANK, 0xFF);
	set_bank(BOARD_BANK, 0);
	RAM_BANK = SNAKE_BANK;
	x = (PLAYFIELD_END_X-PLAYFIELD_START_X)>>1;
	x += PLAYFIELD_START_X;
	y = (PLAYFIELD_END_Y-PLAYFIELD_START_Y)>>1;
	y += PLAYFIELD_START_Y;
	increase_length(x, y--);
	increase_length(x, y--);
	increase_length(x, y--);
	make_apple();
	redraw_game();
}
void set_palette_entry(uint8_t idx, uint8_t r, uint8_t g, uint8_t b) {
	uint8_t bg;
	uint8_t _r;
	VERA.control |= 1;
	VERA.address = 0xFA00 + ((uint16_t)idx * 2);
	VERA.address_hi = 0x11;
	bg = b & 0xF;
	bg |= ((g & 0xF) << 4);
	_r = r & 0xF;
	VERA.data1 = bg;
	VERA.data1 = _r;
}
static size_t menu_y = 0;
static size_t menu_width = 10;
void skip_menu_item(const char *text, bool selected)
{
	size_t string_len = strlen(text);
	size_t diff = (menu_width - string_len) - 2;
	size_t string_start = diff >> 1;
	uint16_t x = 20 - (menu_width >> 1);
	menu_y++;
	if (selected)
		set_focus((x + string_start) << 3, menu_y << 3);
}
void draw_menu_item(const char *text, bool selected) {
	size_t string_len = strlen(text);
	size_t diff = (menu_width - string_len) - 2;
	size_t string_start = diff>>1;
	size_t string_end = (diff>>1)+(diff&1);
	size_t i = 0;
	uint16_t x = 20 - (menu_width >> 1);
	gotoxy(x, ++menu_y);
	if (selected) set_focus((x + string_start) << 3, menu_y << 3);
	textcolor(6);
	bgcolor(0);
	draw_raw_char(ML_BORDER, 6, 0);
	textcolor(1);
	bgcolor(6);
	for (; i < string_start; i++) {
		cputc(' ');
	}
	printf("%s", text);
	for (i = 0; i < string_end; i++) {
		cputc(' ');
	}
	textcolor(6);
	bgcolor(0);
	draw_raw_char(MR_BORDER, 6, 0);
}
void draw_menu_separator() {
	size_t i;
	gotoxy(20-(menu_width>>1), ++menu_y);
	textcolor(6);
	bgcolor(0);
	draw_raw_char(ML_BORDER, 6, 0);
	textcolor(1);
	bgcolor(6);
	for (i = 0; i < menu_width - 2; i++) {
		draw_raw_char(SEPARATOR, 1, 6);
	}
	textcolor(6);
	bgcolor(0);
	draw_raw_char(MR_BORDER, 6, 0);
}
void skip_menu_title() {
	menu_y = 6 + (composite ? 1 : 0) + 2;
	slider_track_id = 0;
}
void draw_menu_title(const char *text, size_t len) {
	size_t string_len;
	size_t diff;
	size_t string_start;
	size_t string_end;
	size_t i;
	slider_track_id = 0;
	string_len = strlen(text);
	diff = (len - string_len) - 2;
	string_start = diff>>1;
	string_end = (diff>>1)+(diff&1);
	menu_width = len;
	menu_y = 6 + (composite ? 1 : 0);
	bgcolor(0);
	textcolor(6);
	gotoxy(20-(len>>1), menu_y++);
	draw_raw_char(TL_BORDER, 6, 0);
	for (i = 0; i < len - 2; i++) {
		draw_raw_char(TC_BORDER, 6, 0);
	}
	draw_raw_char(TR_BORDER, 6, 0);
	gotoxy(20-(len>>1), menu_y++);
	draw_raw_char(ML_BORDER, 6, 0);
	bgcolor(6);
	textcolor(1);
	for (i = 0; i < string_start; i++) {
		cputc(' ');
	}
	printf("%s", text);
	for (i = 0; i < string_end; i++) {
		cputc(' ');
	}
	draw_raw_char(MR_BORDER, 6, 0);
	bgcolor(0);
	textcolor(6);
	menu_y--;
	draw_menu_separator();
}
void end_menu() {
	size_t i = 0;
	gotoxy(20-(menu_width>>1), ++menu_y);
	bgcolor(0);
	textcolor(6);
	draw_raw_char(BL_BORDER, 6, 0);
	for (; i < menu_width-2; i++) {
		draw_raw_char(BC_BORDER, 6, 0);
	}
	draw_raw_char(BR_BORDER, 6, 0);
}
uint8_t title_clock = 0;
clock_t curtime = 0, prevtime = 0, ticks = 0, jiffies = 0;
void init_time() {
	prevtime = curtime = clock();
	jiffies = ticks = 0;
}
int16_t l0_brightness = 255;
int16_t l0_tgt_brightness = 255;
int16_t l1_brightness = 255;
int16_t l1_tgt_brightness = 255;
void update_time() {
	prevtime = curtime;
	curtime += get_vsync_count();
	jiffies = curtime - prevtime;
	title_clock += jiffies;
	audio_update(jiffies);
	ticks = get_music_ticks();
}
void move_title() {
	size_t i;
	for (i = 0; i < jiffies; i++) {
		title_x -= signdiff(title_x, target_title_x) << 1;
		l0_brightness -= (signdiff(l0_brightness, l0_tgt_brightness)) << 3; 
		l1_brightness -= (signdiff(l1_brightness, l1_tgt_brightness)) << 3; 
		if (l0_brightness > 255) {
			l0_brightness = 255;
		} else if (l0_brightness < 0) {
			l0_brightness = 0;
		}
		if (l1_brightness > 255) {
			l1_brightness = 255;
		} else if (l1_brightness < 0) {
			l1_brightness = 0;
		}
		animate_l0_palette(l0_brightness);
		animate_l1_palette(l1_brightness);
	}
	update_title(title_clock, title_x);
}
void enter_menu() {
	play_menu_music();
	l0_tgt_brightness = l1_tgt_brightness = 255;
	target_title_x = title_x_in_menu;
	while (l0_brightness != l0_tgt_brightness || l1_brightness != l1_tgt_brightness) {
		update_time();
		move_title();
		update_inputs();
	}
	bgcolor(0);
	textcolor(0);
	clrscr();
	clear_slider_tracks();
	clear_focus();
	l1_tgt_brightness = 0;
}
void exit_menu() {
	vera_layer_enable(0b11);
}
extern const char *version_string;
void credits()
{
	InputAction actions = 0;
	size_t menu_width = 22;
	size_t version_text_width = 0;
	enter_menu();
	target_title_x = title_x_in_menu;
	version_text_width = strlen(version_string) + 4;
	if (version_text_width > menu_width) {
		menu_width = version_text_width;
	}
	draw_menu_title("Credits and Version", menu_width);
	draw_menu_item("Game by Cutiemeow32", false);
	draw_menu_item("Music by Crisps", false);
	draw_menu_separator();
	draw_menu_item(version_string, false);
	draw_menu_separator();
	draw_menu_item(zsmkit_version_string, false);
	draw_menu_item("by MooingLemur", false);
	draw_menu_item("and contributors", false);
	draw_menu_separator();
	draw_menu_item("Quit", true);
	end_menu();
	while (1)
	{
		move_title();
		update_inputs();
		actions = inputs_kbd_pressed();
		if (actions & (Down|Up)) {
			play_fail_move();
		}
		if (actions & (Start|A)) {
			init_time(); // For some reason the menu select bugs out if I don't do this.
			play_menu_select();
			break;
		}
		update_time();
	}
	exit_menu();
}
void slider(const char *text, uint8_t value, bool selected, const char *post_fmt) {
	
	size_t string_len = strlen(text);
	size_t diff = (menu_width - string_len) - 3;
	size_t slider_len = diff;
	size_t i;
	size_t menu_x = 20-(menu_width>>1);
	uint32_t min_pos_x = menu_x + string_len;
	uint32_t max_pos_x;
	size_t post_strlen;
	post_strlen = snprintf(NULL, 0, post_fmt, value);
	slider_len -= post_strlen;
	max_pos_x = min_pos_x + slider_len;
	gotoxy(menu_x, ++menu_y);
	if (selected) set_focus(menu_x << 3, menu_y << 3);
	textcolor(6);
	bgcolor(0);
	draw_raw_char(ML_BORDER, 6, 0);
	textcolor(1);
	bgcolor(6);
	printf("%s", text);
	cputc(' ');
	draw_raw_char(SLIDER_L, 0, 6);
	for (i = 0; i < slider_len - 2; i++) {
		draw_raw_char(SLIDER_M, 0, 6);
	}
	draw_raw_char(SLIDER_R, 0, 6);
	printf(post_fmt, value);
	draw_raw_char(MR_BORDER, 6, 0);
	min_pos_x = (((min_pos_x << 3) - 4 - (post_strlen & 1)) * (255 - value)) >> 8;
	max_pos_x += (((max_pos_x << 3) - 8) * value) >> 8;
	min_pos_x -= 6;
	max_pos_x -= 6;
	if (post_strlen & 1)
	{
		min_pos_x += 2;
		max_pos_x += 2;
	}
	slider_track(slider_track_id++, min_pos_x + max_pos_x, (menu_y << 3) - 1);
}
void fakesnake(uint16_t x, uint16_t y) {
	static uint8_t frame = 0;
	size_t i = 0;
	SnakeData *old_snake_head = snake_head;
	SnakeData *old_snake_tail = snake_tail;
	size_t old_snake_len = snake_length;
	SnakeData fake_snake[8];
	snake_head = fake_snake;
	snake_tail = fake_snake + 8;
	snake_length = 8;

	frame -= ticks;
	frame %= 8;
	for (i = 0; i < 8; i++) {
		fake_snake[i].i = i;
		switch ((frame + i) % 8) {
			case 0:
			case 6:
			case 7:
				fake_snake[i].x = 0;
				break;
			case 1:
			case 5:
				fake_snake[i].x = 1;
				break;
			case 2:
			case 3:
			case 4:
				fake_snake[i].x = 2;
				break;
		}
		switch ((frame + i) % 8) {
			case 0:
			case 1:
			case 2:
				fake_snake[i].y = 0;
				break;
			case 3:
			case 7:
				fake_snake[i].y = 1;
				break;
			case 4:
			case 5:
			case 6:
				fake_snake[i].y = 2;
				break;
		}
		fake_snake[i].x += x;
		fake_snake[i].y += y;
	}
	draw_snake();
	snake_head = old_snake_head;
	snake_tail = old_snake_tail;
	snake_length = old_snake_len;
}
void volume_options() {

	InputAction actions = 0;
	size_t menuidx = 0;
	uint8_t *val;
	enter_menu();
	target_title_x = title_x_in_menu;
	clear_slider_tracks();
	draw_menu_title("Volume Mixer", 35);
	slider("Music", music_atten, true, "$%02x/$ff");
	slider("SFX", sfx_atten, false, "$%02x/$ff");
	draw_menu_item("Back", menuidx == 2);
	end_menu();
	while (1)
	{
		move_title();
		update_inputs();
		actions = inputs_kbd_pressed();
		skip_menu_title();
		slider("Music", music_atten, menuidx == 0, "$%02x/$ff");
		slider("SFX", sfx_atten, menuidx == 1, "$%02x/$ff");
		skip_menu_item("Back", menuidx == 2);
		val = NULL;
		switch (menuidx) {
			case 0: val = &music_atten; break;
			case 1: val = &sfx_atten; break;
		}
		if (actions & Left) {
			if (val != NULL) {
				if ((*val) > 0xF0) {
					(*val) = 0xF0;
					play_menu_move();
				} else if ((*val) >= 0x10) {
					(*val) -= 0x10;
					play_menu_move();
				} else if ((*val) != 0x00) {
					(*val) = 0x00;
					play_menu_move();
				} else {
					play_fail_move();
				}
			}
		}
		if (actions & Right) {
			if (val != NULL) {
				if ((*val) < 0x10) {
					(*val) = 0x10;
					play_menu_move();
				} else if ((*val) < 0xF0) {
					(*val) += 0x10;
					play_menu_move();
				} else if ((*val) != 0xFF) {
					(*val) = 0xFF;
					play_menu_move();
				} else {
					play_fail_move();
				}
			}
		}
		update_menu_idx(actions, 2, &menuidx);
		if (actions & A) {
			if (menuidx == 2) {
				play_menu_select();
				break;
			} else {
				play_fail_move();
			}
		}
		update_time();
	}
	exit_menu();
}
static char colour_text[8];
void begin_options(size_t menuidx)
{
	snprintf(colour_text, 8, "#%0x%0x%0x%0x%0x%0x", snake_color->r, snake_color->r, snake_color->g, snake_color->g, snake_color->b, snake_color->b);
	draw_menu_title("Options", 28);
	draw_menu_item(snake_colour_text, false);
	draw_menu_item(colour_text, false);
	slider("R", (snake_color->r << 4) | snake_color->r, menuidx == 0, "");
	slider("G", (snake_color->g << 4) | snake_color->g, menuidx == 1, "");
	slider("B", (snake_color->b << 4) | snake_color->b, menuidx == 2, "");
	draw_menu_item(next_language_text, menuidx == 3);
	draw_menu_item("Volume Mixer", menuidx == 4);
	draw_menu_item("Back", menuidx == 5);
	end_menu();
}
void options()
{
	InputAction actions = 0;
	size_t menuidx = 0;
	size_t x, y;
	uint8_t *val;
	memset(colour_text, 0, sizeof(colour_text));
	enter_menu();
	target_title_x = title_x_in_menu;
	for (x = BORDER_X1; x <= BORDER_X2; x++)
	for (y = BORDER_Y1; y <= BORDER_Y2; y++) {
		draw_cell(x, y, 0, 0, false, false);
	}
	begin_options(menuidx);
	
	while (1)
	{
		move_title();
		update_inputs();
		actions = inputs_kbd_pressed();
		skip_menu_title();
		snprintf(colour_text, 8, "#%0x%0x%0x%0x%0x%0x", snake_color->r, snake_color->r, snake_color->g, snake_color->g, snake_color->b, snake_color->b);		skip_menu_item(snake_colour_text, false);
		draw_menu_item(colour_text, false);
		slider("R", (snake_color->r << 4) | snake_color->r, menuidx == 0, "");
		slider("G", (snake_color->g << 4) | snake_color->g, menuidx == 1, "");
		slider("B", (snake_color->b << 4) | snake_color->b, menuidx == 2, "");
		skip_menu_item(next_language_text, menuidx == 3);
		skip_menu_item("Volume Mixer", menuidx == 4);
		skip_menu_item("Back", menuidx == 5);
		l0_tgt_brightness = menuidx < 3 ? 0 : 255;
		update_snake_color();
		fakesnake(19, menu_y+4);
		val = NULL;
		switch (menuidx) {
			case 0: val = &snake_color->r; break;
			case 1: val = &snake_color->g; break;
			case 2: val = &snake_color->b; break;
		}
		if (actions & Left) {
			if (val != NULL) {
				if ((*val) > 0) {
					(*val)--;
					play_menu_move();
				} else {
					play_fail_move();
				}
			}
		}
		if (actions & Right) {
			if (val != NULL) {
				if ((*val) < 0xF) {
					(*val)++;
					play_menu_move();
				} else {
					play_fail_move();
				}
			}
		}
		update_menu_idx(actions, 5, &menuidx);
		if (actions & A) {
			switch (menuidx) {
				case 3:
					british = !british;
					loadlang(british);
					begin_options(menuidx);
					break;
				case 4:
					l0_tgt_brightness = 255;
					play_menu_select();
					volume_options();
					enter_menu();
					begin_options(menuidx);
					break;
				case 5:
					play_menu_select();
					goto options_end;
				default:
					play_fail_move();
					break;
			}
		}
		update_time();
	}
options_end:
	save_config();
	exit_menu();
}
void draw_high_score_menu(bool include_current_score) {
	static char buf[16];
	size_t len;
	if (include_current_score) {
		len = snprintf(buf, 16, "%0lu", score);
		gotoxy(18, 26);
		printf("Score:");
		gotoxy(20 - (len >> 1), 27);
		printf("%s", buf);
		len = snprintf(buf, 16, "%0lu", high_score.num);
		gotoxy(18, 28);
		printf("High:");
	} else {
		len = snprintf(buf, 16, "%0lu", high_score.num);
		gotoxy(18, 27);
		printf("High");
		gotoxy(18, 28);
		printf("Score:");
	}
	gotoxy(20 - (len >> 1), 29);
	printf("%s", buf);
}
void begin_select_language_menu(size_t menuidx) {

	draw_menu_title("Select Language", 28);
	draw_menu_item(next_language_text, menuidx == 0);
	draw_menu_item("Continue", menuidx == 1);
	end_menu();
}
void startup_chime()
{

	size_t delay = 10;
	if (!sfx_playing())
		delay = 0;
	while (sfx_playing())
	{
		update_time();
		move_title();
	}
	for (; delay > 0;)
	{
		update_time();
		move_title();
		delay -= jiffies;
		if (delay > 10)
		{ // Undeflow
			delay = 0;
		}
	}
	play_eat_apple();
}
void select_language_menu()
{
	size_t menuidx = 0;
	InputAction actions = 0;
	enter_menu();
	begin_select_language_menu(menuidx);
	startup_chime();
	target_title_x = title_x_in_menu;
	while (1)
	{
		move_title();
		update_inputs();
		actions = inputs_kbd_pressed();
		skip_menu_title();
		skip_menu_item(next_language_text, menuidx == 0);
		skip_menu_item("Continue", menuidx == 1);
		update_menu_idx(actions, 2, &menuidx);
		if (actions & Start)
		{
			init_time(); // For some reason the menu select bugs out if I don't do this.
			play_menu_select();
			while (true)
			{
				move_title();
				update_inputs();
				if (inputs_just_released() & Start)
				{
					break;
				}
				// Make sure the title moves the correct amount.
				update_time();
			}
			break;
		}
		if (actions & A)
		{
			init_time(); // For some reason the menu select bugs out if I don't do this.
			play_menu_select();
			switch (menuidx)
			{
			case 0:
				british = !british;
				loadlang(british);
				begin_select_language_menu(menuidx);
				break;
			default:
				goto sel_lang_menu_end;
			}
		}
		update_time();
	}
sel_lang_menu_end:
	save_config();
	exit_menu();
}
void begin_main_menu(size_t menuidx) {
	draw_menu_title("Main Menu", 21);
	draw_menu_item("Start", menuidx == 0);
	draw_menu_item("Options", menuidx == 1);
	draw_menu_item("Credits and Version", menuidx == 2);
	draw_menu_item("Quit", menuidx == 3);
	end_menu();
	draw_high_score_menu(false);
}
void main_menu() {
	InputAction actions = 0;
	size_t menuidx = 0;
	target_title_x = title_x_in_menu;
	if (lang_set) {
		enter_menu();
		begin_main_menu(menuidx);
		startup_chime();
	} else
	{
		select_language_menu();
		enter_menu();
		begin_main_menu(menuidx);
	}
	while (1)
	{
		move_title();
		update_inputs();
		actions = inputs_kbd_pressed();
		skip_menu_title();
		skip_menu_item("Start", menuidx == 0);
		skip_menu_item("Options", menuidx == 1);
		skip_menu_item("Credits and Version", menuidx == 2);
		skip_menu_item("Quit", menuidx == 3);
		update_menu_idx(actions, 3, &menuidx);
		if (actions & Start) {
			init_time(); // For some reason the menu select bugs out if I don't do this.
			play_menu_select();
			while (true) {
				move_title();
				update_inputs();
				if (inputs_just_released() & Start) {
					break;
				}
				// Make sure the title moves the correct amount.
				update_time();
			}
			reset();
			restarted = true;
			break;
		}
		if (actions & A) {
			init_time(); // For some reason the menu select bugs out if I don't do this.
			play_menu_select();
			switch (menuidx) {
				case 0:
					reset();
					restarted = true;
					goto menu_end;
				case 1:
					options();
					enter_menu();
					begin_main_menu(menuidx);
					break;
				case 2:
					credits();
					enter_menu();
					begin_main_menu(menuidx);
					break;
				default:
					done = true;
					goto menu_end;
				}
		}
		update_time();
	}
	menu_end:
	exit_menu();
}
void begin_pausemenu(size_t menuidx) {
	draw_menu_title("Paused", 21);
	draw_menu_item("Continue", menuidx == 0);
	draw_menu_item("Options", menuidx == 1);
	draw_menu_item("Retry!", menuidx == 2);
	draw_menu_item("Credits and Version", menuidx == 3);
	draw_menu_item("Quit", menuidx == 4);
	end_menu();
	draw_high_score_menu(true);
}
void pausemenu()
{
	InputAction actions = 0;
	size_t menuidx = 0;
	play_menu_move();
	enter_menu();
	target_title_x = title_x_in_menu;
	begin_pausemenu(menuidx);
	
	while (1)
	{
		move_title();
		update_inputs();
		actions = inputs_kbd_pressed();
		skip_menu_title();
		skip_menu_item("Continue", menuidx == 0);
		skip_menu_item("Options", menuidx == 1);
		skip_menu_item("Retry!", menuidx == 2);
        skip_menu_item("Credits and Version", menuidx == 3);
		skip_menu_item("Quit", menuidx == 4);

		update_menu_idx(actions, 4, &menuidx);
		if (actions & Start) {
			init_time(); // For some reason the menu select bugs out if I don't do this.
			play_menu_select();
			while (true) {
				move_title();
				update_inputs();
				if (inputs_just_released() & Start) {
					break;
				}
				// Make sure the title moves the correct amount.
				update_time();
			}
			break;
		}
		if (actions & A) {
			init_time(); // For some reason the menu select bugs out if I don't do this.
			play_menu_select();
			switch (menuidx) {
				case 0:
					goto pausemenu_end;
				case 1:
					options();
					enter_menu();
					begin_pausemenu(menuidx);
					update_snake_color();
					break;
				case 2:
					reset();
					restarted = true;
					goto pausemenu_end;
                case 3:
                    credits();
					enter_menu();
					begin_pausemenu(menuidx);
					break;
				default:
					done = true;
					goto pausemenu_end;
			}
			// Can't do break here because the options menu should not exit this menu.
		}
		update_time();
	}
pausemenu_end:
	exit_menu();
}
void begin_gameover(size_t menuidx)
{
	draw_menu_title("You lose", 10);
	draw_menu_item("Retry!", menuidx == 0);
	draw_menu_item("Quit", menuidx == 1);
	end_menu();
}
void gameover()
{
	size_t menuidx = 0;
	InputAction actions = 0;
	play_game_over();
	enter_menu();
	begin_gameover(menuidx);
	target_title_x = title_x_in_menu;
	while (1) {
		move_title();
		update_inputs();
		actions = inputs_kbd_pressed();
		gotoxy(0, 1);
		skip_menu_title();
		skip_menu_item("Retry!", menuidx == 0);
		skip_menu_item("Quit", menuidx == 1);
		update_menu_idx(actions, 1, &menuidx);
		if (actions & Start) {
			init_time(); // For some reason the menu select bugs out if I don't do this.
			play_menu_select();
			while (true) {
				move_title();
				update_inputs();
				if (inputs_just_released() & (Start|A)) {
					break;
				}
				// Make sure the title moves the correct amount.
				update_time();
			}
			reset();
			restarted = true;
			break;
		}
		if (actions & A) {
			init_time(); // For some reason the menu select bugs out if I don't do this.
			play_menu_select();
			if (menuidx == 0) {
				reset();
				restarted = true;
				break;
			} else {
				done = true;
			}
		}
		if (done) {
			break;
		}
		update_time();
	}
	exit_menu();
}
void enter_game() {
	play_game_music();
	l0_tgt_brightness = l1_tgt_brightness = 255;
	target_title_x = title_x_outside_menu;
	init_time();
	while (l0_brightness != l0_tgt_brightness || l1_brightness != l1_tgt_brightness) {
		update_time();
		move_title();
	}
	bgcolor(0);
	textcolor(0);
	clrscr();
	draw_game_text();
	redraw_game();
	clear_slider_tracks();
	clear_focus();
	l1_tgt_brightness = l0_tgt_brightness = 0;
	while (l0_brightness != l0_tgt_brightness || l1_brightness != l1_tgt_brightness) {
		update_time();
		move_title();
	}
}
void ingame() {
	InputAction actions = 0;
	size_t i = 0;
	init_time();
	enter_game();
	while (true) {
		move_title();
		update_inputs();
		actions = inputs_pressed();
		if (actions & Up && SnakeDirection != DirSouth) {
			MoveDirection = DirNorth;
		} else if (actions & Down && SnakeDirection != DirNorth) {
			MoveDirection = DirSouth;
		} else if (actions & Left && SnakeDirection != DirEast) {
			MoveDirection = DirWest;
		} else if (actions & Right && SnakeDirection != DirWest) {
			MoveDirection = DirEast;
		}
		if (actions & Start) {
			pausemenu();
			if (!done) {
				enter_game();
			}
		}
		if (restarted) {
			restarted = false;
			continue;
		}
		if (done) {
			break;
		}
		for (i = 0; i < ticks; i++) {
			if (!move_snake(MoveDirection)) {
				gameover();
				if (!done) {
					enter_game();
				}
			} else {
				score += snake_length - 2;
				if (score < snake_length - 2) {
					score = UINT32_MAX;
				}
				if (score > high_score.num) {
					high_score.num = score;
				}
			}
			if (done || restarted) {
				break;
			}
		}
		if (restarted) {
			restarted = false;
			continue;
		}
		if (done) {
			break;
		}
		redraw_snake();
		update_time();
		draw_game_text();
	}
    do_save();
}
void do_load() {
    cbm_open(2, 8, 2, "save.bin,p,r");
	cbm_read(2, &high_score.arr[0], 4);
    cbm_close(2);
}
void do_save() {
    uint8_t *high_score_ptr = &high_score.arr[0];
    uint8_t i = 0;
    cbm_open(2, 8, 2, "@:save.bin,p,w");
	cbm_k_ckout(2);
	cbm_k_chrout(*(high_score_ptr++));
	cbm_k_chrout(*(high_score_ptr++));
	cbm_k_chrout(*(high_score_ptr++));
	cbm_k_chrout(*(high_score_ptr));
	cbm_k_clrch();
	cbm_close(2);
}
int main(int argc, char **argv) {
	int mode = 0;
	mode = videomode(0x80);
	update_composite();
	high_score.num = 0;
	textcolor(4);
	bgcolor(0);
	init_layer0();
	animate_l0_palette(255);
	save_l1_palette();
	l1_tgt_brightness = 0;
	l1_brightness = 0;
	l0_tgt_brightness = 255;
	l0_brightness = 255;
	animate_l1_palette(0);
	animate_l0_palette(255);
	audio_init();
	set_vsync_isr();
	reset();
	set_palette_entry(0, 0xF, 0xF, 0xF);
	draw_snake();
	load_sprites();
	setup_title();
	title_x = title_x_in_menu;
	update_title(title_clock, title_x);
	show_title();
	upload_font();
	vera_layer_enable(0b11);
	init_time();
	setup_focus();
	init_config();
	load_config();
	loadlang(british);
    do_load();
	done = false;
	restarted = false;
	while (1) {
		main_menu();
		if (done) {
			break;
		} else if (!restarted) {
			continue;
		}
		ingame();
		done = false;
	}
	while (sfx_playing()) {
		update_time();
	}
	stop_sfx();
	audio_update(0);
	videomode(mode);
		save_config();
	reboot();
	return 0;
}
