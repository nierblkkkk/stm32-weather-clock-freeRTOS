#ifndef _UI_H_
#define _UI_H_
#include "font.h"
#include "image_tv.h"

#define UI_WIDTH  240
#define UI_HEIGHT 320
#define mkcolor(r, g, b) (((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3))

void ui_Init(void);
void ui_Fill_Color(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void ui_Draw_Image(uint16_t x, uint16_t y, const image_t *image);
void ui_Write_String(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color, const font_t *font);
#endif
