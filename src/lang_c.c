#include <stdbool.h>
#include <cbm.h>
#include <cx16.h>
#include "macptr.h"


#pragma data-name(push, "LANG")
extern void lang_start;
extern const char *snake_colour_text;
extern const char *next_language_text;
#pragma data-name(pop)
extern void _LANG_LEN__;
void loadlang(bool british)
{
    static const char *path;
    path = british ? "gb.loc" : "us.loc";
    cbm_open(2, 8, 2, path);
    cbm_k_chkin(2);
    cx16_k_macptr((uint8_t)&_LANG_LEN__, true, &lang_start);
    cbm_k_clrch();
    cbm_close(2);
}