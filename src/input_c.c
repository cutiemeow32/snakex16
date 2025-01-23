#include <stdint.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <conio.h>
extern uint8_t timers[16];
extern uint16_t inputs_pressed();
extern uint16_t inputs_just_pressed();
extern uint16_t kbd_actions;
extern clock_t jiffies;
#define BITMASK_16(x) (((uint16_t)1) << ((uint16_t)(x)))
#define BUTTONS (12)
bool kbd_actions_initialized = false;
void update_kbd_actions() {
    uint8_t i;
    uint16_t pressed;
    uint16_t just_pressed;
    uint16_t new_actions;
    char *btns = "><V^+-YBRLXA";
    if (!kbd_actions_initialized) {
        kbd_actions_initialized = true;
        memset(timers, 0, 16);
        kbd_actions = 0;
    }
    pressed = inputs_pressed();
    for (i = 0; i < BUTTONS; i++) {
        if (pressed & BITMASK_16(i)) {
            uint16_t tmp = timers[i];
            clock_t tmp2 = jiffies;
            if (tmp2 > 0xFF) tmp2 = 0xFF;
            tmp += tmp2;
            if (tmp > 0xFF) tmp = 0xFF;
            timers[i] = (uint8_t)tmp;
        } else {
            timers[i] = 0;
        }
    }
    new_actions = 0;
    just_pressed = inputs_just_pressed();
    for (i = 0; i < BUTTONS; i++) {
        bool pressed = (timers[i] == 1) || (timers[i] > 60) | (just_pressed & BITMASK_16(i));
        if (pressed) {
            new_actions |= BITMASK_16(i);
        }
    }
    kbd_actions = new_actions;
}