#ifndef __ST7789_H
#define __ST7789_H

#include <stdbool.h>
#include <stdint.h>
#include "font.h"
#include "image_tv.h"

void st7789_Init(void);
void st7789_set_backlight(bool on);
void st7789_Init_Display(void);
void st7789_Fill_Color(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void st7789_Draw_Image(uint16_t x, uint16_t y, const image_t *image);
void st7789_Write_String(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color, const font_t *font);

#endif /* __ST7789_H */
