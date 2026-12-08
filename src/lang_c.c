#include <stdbool.h>
#include <cbm.h>
#include <cx16.h>
#include <stdio.h>
#include "macptr.h"


extern void lang_start;
extern const char *snake_colour_text;
extern const char *next_language_text;
extern uint8_t lang_len;
void loadlang(bool british)
{
    const char *path = british ? "gb.loc" : "us.loc";
    // WHY DO I NEED THIS?!
    cbm_close(2);
    cbm_open(2, 8, 2, path);
    cbm_k_chkin(2);
    cx16_k_macptr(lang_len, true, &lang_start);
    cbm_k_clrch();
    cbm_close(2);
}