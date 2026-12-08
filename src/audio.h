#ifndef AUDIO_H
#define AUDIO_H
#include <time.h>
#include <stdbool.h>
#include <stdint.h>
extern uint8_t zsmkit_major_version;
extern uint8_t zsmkit_minor_version;
extern char zsmkit_version_string[64];
typedef enum
{
	AudioChannelMusic = 0,
	AudioChannelSfx = 1,
	AudioChannelMenu = 2
} AudioChannel;
void play_eat_apple();
void play_drink_poison();
void play_game_over();
void play_fail_move();
void audio_update(clock_t jiffies);
void audio_init();
void stop_sfx();
void play_menu_move();
void play_menu_select();
void play_music_id(uint8_t id);
void play_menu_music();
void play_game_music();
void stop_music();
bool sfx_playing();
clock_t get_music_ticks();
void mute_channel(AudioChannel channel, bool muted);
#endif