#include "audio.h"
#include <stdint.h>
#include <cx16.h>
#include <stdlib.h>
#include <stdbool.h>
#include "zsmkit.h"
#include <cbm.h>
#include "options.h"
#include <string.h>
#include <stdio.h>
extern void *apple_zsm;
extern void *poison_zsm;
extern void *gameover_zsm;
extern void *menu_move_zsm;
extern void *menu_select_zsm;
extern void *fail_move_zsm;
#define ZSMKIT_BANK 3
#define AUDIO_BANK_START 5
uint8_t music_id = 0;
clock_t music_ticks;
clock_t prev_music_ticks;
clock_t music_jiffies;
clock_t prev_music_jiffies;
uint8_t zsmkit_data[256];
uint8_t zsmkit_minor_version;
uint8_t zsmkit_major_version;
const char *zsmkit_version_string_format = "ZSMKit V%d.%d";
char zsmkit_version_string[64];
void stop_channel(bool second_channel)
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	zsm_rewind(second_channel ? 5 : 4);
	RAM_BANK = bank;
}
void stop_sfx() {
	stop_channel(false);
	stop_channel(true);
}
void play_drink_poison()
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	stop_channel(false);
	zsm_setbank(4, AUDIO_BANK_START);
	zsm_setmem(4, poison_zsm);
	zsm_play(4);
	RAM_BANK = bank;
}
uint16_t load_headerless(uint8_t dev, uint16_t addr, char *name) {
	cbm_k_setlfs(1, dev, 2);
	cbm_k_setnam(name);
	return cbm_k_load(0, addr);
}
void audio_init() {
    uint8_t bank = RAM_BANK;
	struct _zsm_version version;
	RAM_BANK = ZSMKIT_BANK;
	load_headerless(8, BANK_RAM, "zsmkit.bin");
	zsm_init_engine((uint16_t)zsmkit_data, ZSMKIT_BANK);
	version = zsmkit_version();
	zsmkit_major_version = version.majorVersion;
	zsmkit_minor_version = version.minorVersion;
	memset(zsmkit_version_string, 0, sizeof(zsmkit_version_string));
	snprintf(zsmkit_version_string, 64, zsmkit_version_string_format, zsmkit_major_version, zsmkit_minor_version);
	RAM_BANK = AUDIO_BANK_START;
	load_headerless(8, BANK_RAM, "sfx.bin");
	//RAM_BANK = ZSMKIT_BANK;
	music_id = 0;
	prev_music_ticks = 0;
	music_ticks = 0;
	stop_music();
	stop_sfx();
	RAM_BANK = bank;
}
void play_game_over()
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	stop_channel(false);
	zsm_setbank(4, AUDIO_BANK_START);
	zsm_setmem(4, gameover_zsm);
	zsm_play(4);
	RAM_BANK = bank;
}
void play_eat_apple()
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	stop_channel(false);
	zsm_setbank(4, AUDIO_BANK_START);
	zsm_setmem(4, apple_zsm);
	zsm_play(4);
	RAM_BANK = bank;
}
void play_menu_move()
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	stop_channel(true);
	zsm_setbank(2, AUDIO_BANK_START);
	zsm_setmem(2, menu_move_zsm);
	zsm_play(2);
	RAM_BANK = bank;
}
void play_menu_select()
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	stop_channel(true);
	zsm_setbank(5, AUDIO_BANK_START);
	zsm_setmem(5, menu_select_zsm);
	zsm_play(5);
	RAM_BANK = bank;
}
void play_fail_move()
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	stop_channel(true);
	zsm_setbank(5, AUDIO_BANK_START);
	zsm_setmem(5, fail_move_zsm);
	zsm_play(5);
	RAM_BANK = bank;
}
void set_volume(uint8_t prior, uint8_t volume)
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	zsm_setatten(prior, (0xFF-volume)>>2);
	RAM_BANK = bank;
}
void audio_update(clock_t jiffies) {
	set_volume(0, music_atten);
	set_volume(4, sfx_atten);
	set_volume(5, sfx_atten);
	prev_music_ticks = music_ticks;
	prev_music_jiffies = music_jiffies;
	music_jiffies += jiffies;
	music_ticks = ((music_jiffies << 2) / 15) >> 2;
}
bool sfx_playing() {
	uint8_t state = 0;
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	state = zsm_getstate(4).state | zsm_getstate(5).state;
	RAM_BANK = bank;
	return ((state & PLAYING) & ((~state) & PLAYING)) ? true : false;
}
void play_music_id(uint8_t id) {
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	if (music_id != id)
	{
		music_ticks = prev_music_ticks = music_jiffies = prev_music_jiffies = 0;
		stop_music();
		switch (id) {
		case 1:
			RAM_BANK = AUDIO_BANK_START + 1;
			load_headerless(8, BANK_RAM, "menu-music.zsm");
			RAM_BANK = ZSMKIT_BANK;
			zsm_setbank(0, AUDIO_BANK_START + 1);
			zsm_setmem(0, BANK_RAM);
			break;
		case 2:
			RAM_BANK = AUDIO_BANK_START + 1;
			load_headerless(8, BANK_RAM, "game-music.zsm");
			RAM_BANK = ZSMKIT_BANK;
			zsm_setbank(0, AUDIO_BANK_START + 1);
			zsm_setmem(0, BANK_RAM);
			break;
		default:
			music_id = 0;
			RAM_BANK = bank;
			return;
		}
		zsm_play(0);
		music_id = id;
	}
	RAM_BANK = bank;
}
void play_menu_music() {
	play_music_id(1);
}
void play_game_music() {
	play_music_id(2);
}
void stop_music()
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	zsm_stop(0);
	zsm_close(0);
	RAM_BANK = bank;
}
clock_t get_music_ticks() {
	return music_ticks - prev_music_ticks;
}
void mute_channel(AudioChannel channel, bool muted)
{
	uint8_t bank = RAM_BANK;
	RAM_BANK = ZSMKIT_BANK;
	if (muted) {
		zsm_setatten(channel, 0);
	} else {
		zsm_setatten(channel, 255);
	}
	RAM_BANK = bank;
}
