#ifndef FONT_H
#define FONT_H
#define TL_BORDER 0x70
#define TC_BORDER 0x71
#define TR_BORDER 0x72
#define ML_BORDER 0x73
#define MC_BORDER 0x20
#define SEPARATOR 0x74
#define MR_BORDER 0x75
#define BL_BORDER 0x76
#define BC_BORDER 0x77
#define BR_BORDER 0x78
#define SLIDER_L 0x79
#define SLIDER_M 0x7A
#define SLIDER_R 0x7B
#include <stdint.h>
void upload_font();
void draw_raw_char(char chr, uint8_t fg, uint8_t bg);
#endif