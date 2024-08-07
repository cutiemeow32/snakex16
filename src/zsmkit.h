#ifndef ZSMKIT_H
#define ZSMKIT_H
#include <stdint.h>
#include <stdbool.h>
typedef enum {
	ZsmStateNone = 0b00,
	ZsmStatePlaying = 0b01,
	ZsmStateUnplayable = 0b10
} zsm_state_flags_t;
typedef enum {
	ZsmTickAll = 0,
	ZsmTickPcm = 1,
	ZsmTickMusic = 2
} zsm_tick_type_t;
extern void __fastcall__ zsm_init_engine(uint8_t bank);
extern void __fastcall__ zsm_setmem(void *mem, uint8_t priority);
extern void __fastcall__ zsm_setfile(const char *file, uint8_t priority);
extern void* __fastcall__ zsm_loadpcm(void *mem, uint8_t priority);
extern void __fastcall__ zsm_close(uint8_t priority);
extern void __fastcall__ zsm_play(uint8_t priority);
extern void __fastcall__ zsm_stop(uint8_t priority);
extern void __fastcall__ zsm_rewind(uint8_t priority);
extern void __fastcall__ zsm_setatten(uint8_t priority, uint8_t atten);
extern void __fastcall__ zsm_fill_buffers();
extern void __fastcall__ zsm_setlfs(uint8_t priority, uint8_t device, uint8_t lfn);
extern uint16_t __fastcall__ zsm_get_loop_count(uint8_t priority);
extern zsm_state_flags_t __fastcall__ zsm_getstate(uint8_t priority);
extern void __fastcall__ zsm_setrate(uint16_t tick_rate, uint8_t priority);
extern uint16_t __fastcall__ zsm_getrate(uint8_t priority);
extern void __fastcall__ zsm_setloop(bool loop, uint8_t priority);
extern void __fastcall__ zsm_opmatten(uint8_t value, uint8_t channel, uint8_t priority);
extern void __fastcall__ zsm_psgatten(uint8_t value, uint8_t channel, uint8_t priority);
extern void __fastcall__ zsm_pcmatten(uint8_t value, uint8_t priority);
/**
 * @brief Sets a new global interrupt rate in Hz. This will be the number of times per second that ZSMKit expects to have its tick subroutine called to advanced the music data
 * @note If you expect to play PCM sounds, either in songs or as ZSMs, you will still need to call zsm_tick with a value of 1 at a rate of approximately 60 times/second in order to keep the FIFO filled.
 * @param int_rate New rate (integer portion in Hz)
 * @param fraction_rate New rate (fractional portion in 1/256th Hz)
*/
extern void __fastcall__ zsm_set_int_rate(uint8_t int_rate, uint8_t fraction_rate);
/**
 * @brief This routine handles everything necessary to play currently active songs, and feed the PCM FIFO in any PCM events are in progrss. If required, it'll handle restoring channel states if, for instance, a higher priority ZSM ends or is stopped while a lower priority one is also playing.
 * Call this routine once per tick. You'll usually want to do this at the end of your interrupt handler routine. You'll usually want to call this with a value of 0 to tick both music data and PCM. The other values are useful if you want to tick the music at a rate different than 60Hz. You still want to tick the PCM at ~60Hz, then use, for instance, a VIA timer to tick the music data at a different rate
 * ZSMKit will need ot know how often you plan to call its music data tick routine if the valus is not the defualt of 60Hz. Call zsm_set_int_rate to change this value.
*/
extern void __fastcall__ zsm_tick(zsm_tick_type_t tick_type);
/**
 * @brief This sets up a default interrupt service routine that calls zsm_tick on every interrupt. The existing IRQ handler is called afterwards. This will work for the most simple use cases of ZSMKit if there's only one interrupt per frame: VERA's VSYNC interrupt.
*/
extern void __fastcall__ zsm_setisr();
/**
 * @brief This routine removes the ISR that was injected by zsmkit_setisr
*/
extern void __fastcall__ zsm_clearisr();
#endif