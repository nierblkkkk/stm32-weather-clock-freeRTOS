#ifndef __FONT_H
#define __FONT_H
#include <stdint.h>

// !"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\]^_`abcdefghijklmnopqrstuvwxyz{|}~

typedef struct
{
    const char *name;
    const uint8_t *model;
} font_Chinese_t;

typedef struct
{
    uint16_t size; //字段顺序要与保持一致，否则 st7789.c 会把 size/ascii_model/chinese 读错。
    const uint8_t *ascii_model;
		const char *ascii_map;
    const font_Chinese_t *chinese;
} font_t;
extern const font_t font76_maple_bold;
extern const font_t font64_maple_bold;
extern const font_t font54_maple_bold;
extern const font_t font54_maple_bold_sem;
extern const font_t font32_maple_bold;
extern const font_t font24_maple_bold;
extern const font_t font20_maple_bold;
extern const font_t font16_maple_bold;
#endif /* __FONT_H */
