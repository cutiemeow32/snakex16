#include "audio.h"
#include <stdint.h>
#include <cx16.h>
#include <stdlib.h>
#include <stdbool.h>
#include "zsmkit.h"
#include <cbm.h>
#include "options.h"
#include "macptr.h"
extern void *apple_zsm;
extern void *poison_zsm;
extern void *gameover_zsm;
extern void *menu_move_zsm;
extern void *menu_select_zsm;
extern void *fail_move_zsm;
uint8_t music_id = 0;
clock_t music_ticks;
clock_t prev_music_ticks;
clock_t music_jiffies;
clock_t prev_music_jiffies;
void stop_channel(bool second_channel) {
	zsm_stop(second_channel ? 2 : 1);
	zsm_close(second_channel ? 2 : 1);
}
void stop_sfx() {
	stop_channel(false);
	stop_channel(true);
}
void play_drink_poison() {
	stop_channel(false);
	zsm_setmem(poison_zsm, 1);
	zsm_play(1);
}
void audio_init() {
	zsm_init_engine(3);
	music_id = 0;
	prev_music_ticks = 0;
	music_ticks = 0;
	stop_music();
	stop_sfx();
}
void play_game_over() {
	stop_channel(false);
	zsm_setmem(gameover_zsm, 1);
	zsm_play(1);
}
void play_eat_apple() {
	stop_channel(false);
	zsm_setmem(apple_zsm, 1);
	zsm_play(1);
}
void play_menu_move() {
	stop_channel(true);
	zsm_setmem(menu_move_zsm, 2);
	zsm_play(2);
}
void play_menu_select() {
	stop_channel(true);
	zsm_setmem(menu_select_zsm, 2);
	zsm_play(2);
}
void play_fail_move() {
	stop_channel(true);
	zsm_setmem(fail_move_zsm, 2);
	zsm_play(2);
}
void set_volume(uint8_t prior, uint8_t volume) {
	zsm_setatten(prior, (0xFF-volume)>>2);
}
void audio_update(clock_t jiffies) {
	set_volume(0, music_atten);
	set_volume(2, sfx_atten);
	zsm_fill_buffers();
	prev_music_ticks = music_ticks;
	prev_music_jiffies = music_jiffies;
	music_jiffies += jiffies;
	music_ticks = ((music_jiffies << 2) / 15) >> 2;
}
bool sfx_playing() {
	zsm_state_flags_t state;
	state = zsm_getstate(1) | zsm_getstate(2);
	return ((state & (ZsmStatePlaying))&((~state) & ZsmStateUnplayable)) ? true : false;
}
void play_music_id(uint8_t id) {
	if (music_id != id) {
		music_ticks = 0;
		prev_music_ticks = 0;
		music_jiffies = 0;
		prev_music_jiffies = 0;
		stop_music();
		switch (id) {
			case 1:
				zsm_setfile("menu-music.zsm", 0);
				break;
			case 2:
				zsm_setfile("game-music.zsm", 0);
				break;
			default:
				music_id = 0;
				return;
		}
		zsm_play(0);
		music_id = id;
	}
}
void play_menu_music() {
	play_music_id(1);
}
void play_game_music() {
	play_music_id(2);
}
void stop_music() {
	zsm_stop(0);
	zsm_close(0);
}
clock_t get_music_ticks() {
	return music_ticks - prev_music_ticks;
}
void mute_channel(AudioChannel channel, bool muted) {
	if (muted) {
		zsm_setatten(channel, 0);
	} else {
		zsm_setatten(channel, 255);
	}
}