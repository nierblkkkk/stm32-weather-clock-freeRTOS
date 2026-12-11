#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "stm32f4xx.h"
#include "delay.h"
#include "st7789.h"
#include "font.h"
#include "image_tv.h"

// CS —— PE2
// RESET —— PE3
// DC —— PE4
// BL —— PE5
// SCK —— PB13
// MOSI —— PC3
// MISO —— PC2

#define CS_PORT    GPIOE
#define CS_PIN     GPIO_Pin_2
#define RESET_PORT GPIOE
#define RESET_PIN  GPIO_Pin_3
#define DC_PORT    GPIOE
#define DC_PIN     GPIO_Pin_4
#define BL_PORT    GPIOE
#define BL_PIN     GPIO_Pin_5

#define delay_us(x) delay_Us(x)
#define delay_ms(x) delay_Ms(x)

void st7789_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOE, &GPIO_InitStructure);
    GPIO_SetBits(GPIOE, GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5);

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    GPIO_PinAFConfig(GPIOB, GPIO_PinSource13, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource2, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource3, GPIO_AF_SPI2);

    SPI_InitTypeDef SPI_InitStructure;
    SPI_StructInit(&SPI_InitStructure);
    SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStructure.SPI_Mode = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low;
    SPI_InitStructure.SPI_CPHA = SPI_CPHA_1Edge;
    SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
    SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
    SPI_Init(SPI2, &SPI_InitStructure);
    SPI_Cmd(SPI2, ENABLE);	
		st7789_Init_Display();
}

static void st7789_Write_Register(uint8_t reg, uint8_t data[], uint16_t length)
{
    GPIO_ResetBits(CS_PORT, CS_PIN);
    GPIO_ResetBits(DC_PORT, DC_PIN);
    SPI_I2S_SendData(SPI2, reg);
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) != RESET);

    GPIO_SetBits(DC_PORT, DC_PIN); // Data mode
    for (uint16_t i = 0; i < length; i++)
    {
        SPI_I2S_SendData(SPI2, data[i]);
        while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    }
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) != RESET);
    GPIO_SetBits(CS_PORT, CS_PIN);
}

static void st7789_Reset(void)
{
    GPIO_ResetBits(RESET_PORT, RESET_PIN);
    delay_us(20);
    GPIO_SetBits(RESET_PORT, RESET_PIN);
    delay_ms(20);
}

void st7789_Init_Display(void)
{
    delay_ms(10);
    st7789_Reset();

    st7789_Write_Register(0x11, NULL, 0); // Sleep out
    delay_ms(5);

    st7789_Write_Register(0x36, (uint8_t[]){0x00}, 1); // Memory data access control
    st7789_Write_Register(0x3A, (uint8_t[]){0x55}, 1); // 16-bit color mode
    st7789_Write_Register(0xB2, (uint8_t[]){0x0C, 0x0C, 0x00, 0x33, 0x33}, 5); // Porch setting
    st7789_Write_Register(0xB7, (uint8_t[]){0x46}, 1); // Gate control
    st7789_Write_Register(0xBB, (uint8_t[]){0x1B}, 1); // VCOM setting
    st7789_Write_Register(0xC0, (uint8_t[]){0x2C}, 1); // LCM control
    st7789_Write_Register(0xC2, (uint8_t[]){0x01}, 1); // VDV and VRH command enable
    st7789_Write_Register(0xC3, (uint8_t[]){0x0F}, 1); // VRH set
    st7789_Write_Register(0xC4, (uint8_t[]){0x20}, 1); // VDV set
    st7789_Write_Register(0xC6, (uint8_t[]){0x0F}, 1); // Frame rate control
    st7789_Write_Register(0xD0, (uint8_t[]){0xA4, 0xA1}, 2); // Power control 1
    st7789_Write_Register(0xD6, (uint8_t[]){0xA1}, 1); // Display function control
    st7789_Write_Register(0xE0, (uint8_t[]){0xF0, 0x00, 0x06, 0x04, 0x05, 0x05, 0x31, 0x44, 0x48, 0x36, 0x12, 0x12, 0x2B, 0x34}, 14); // Gamma setting
    st7789_Write_Register(0xE1, (uint8_t[]){0xF0, 0x0B, 0x0F, 0x0F, 0x0D, 0x26, 0x31, 0x43, 0x47, 0x38, 0x14, 0x14, 0x2C, 0x32}, 14); // Positive gamma correction
    st7789_Write_Register(0x21, NULL, 0); // Inversion on
    st7789_Write_Register(0x29, NULL, 0); // Display on

    st7789_Fill_Color(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1, 0x0000); // Clear screen with black color
    st7789_set_backlight(true); // Turn on backlight
}

void st7789_set_backlight(bool on)
{
    GPIO_WriteBit(BL_PORT, BL_PIN, on ? Bit_SET : Bit_RESET);
}

void st7789_Fill_Color(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    if (x1 >= ST7789_WIDTH || y1 >= ST7789_HEIGHT || x2 >= ST7789_WIDTH || y2 >= ST7789_HEIGHT || x1 > x2 || y1 > y2)
    {
        return; // Out of bounds
    }

    uint32_t pixels = (x2 - x1 + 1) * (y2 - y1 + 1);
    uint8_t data[2] = {(color >> 8) & 0xff, color & 0xff};
    st7789_Write_Register(0x2A, (uint8_t[]){(x1 >> 8) & 0xff, x1 & 0xff, (x2 >> 8) & 0xff, x2 & 0xff}, 4); // Column address set
    st7789_Write_Register(0x2B, (uint8_t[]){(y1 >> 8) & 0xff, y1 & 0xff, (y2 >> 8) & 0xff, y2 & 0xff}, 4); // Row address set
    st7789_Write_Register(0x2C, NULL, 0); // Memory write

    GPIO_ResetBits(CS_PORT, CS_PIN);
    GPIO_SetBits(DC_PORT, DC_PIN);

    for (uint32_t i = 0; i < pixels; i++)
    {
        SPI_I2S_SendData(SPI2, data[0]);
        while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
        SPI_I2S_SendData(SPI2, data[1]);
        while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    }

    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) != RESET);
    GPIO_SetBits(CS_PORT, CS_PIN);
}

void st7789_Draw_Pixel(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT)
    {
        return; // Out of bounds
    }

    st7789_Write_Register(0x2A, (uint8_t[]){(x >> 8) & 0xff, x & 0xff, (x >> 8) & 0xff, x & 0xff}, 4); // Column address set
    st7789_Write_Register(0x2B, (uint8_t[]){(y >> 8) & 0xff, y & 0xff, (y >> 8) & 0xff, y & 0xff}, 4); // Row address set
    st7789_Write_Register(0x2C, NULL, 0); // Memory write

    GPIO_ResetBits(CS_PORT, CS_PIN);
    GPIO_SetBits(DC_PORT, DC_PIN);

    SPI_I2S_SendData(SPI2, (color >> 8) & 0xff);
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(SPI2, color & 0xff);
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);

    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) != RESET);
    GPIO_SetBits(CS_PORT, CS_PIN);
}

void st7789_Draw_Image(uint16_t x, uint16_t y, const image_t *image)
{
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT || x + image->width > ST7789_WIDTH || y + image->height > ST7789_HEIGHT)
    {
        return;
    }

    st7789_Write_Register(0x2A, (uint8_t[]){(x >> 8) & 0xff, x & 0xff, ((x + image->width - 1) >> 8) & 0xff, (x + image->width - 1) & 0xff}, 4);
    st7789_Write_Register(0x2B, (uint8_t[]){(y >> 8) & 0xff, y & 0xff, ((y + image->height - 1) >> 8) & 0xff, (y + image->height - 1) & 0xff}, 4);
    st7789_Write_Register(0x2C, NULL, 0);

    GPIO_ResetBits(CS_PORT, CS_PIN);
    GPIO_SetBits(DC_PORT, DC_PIN);

    uint32_t length = image->width * image->height * 2;
    for (uint32_t i = 0; i < length; i+=2)
    {
        SPI_I2S_SendData(SPI2, image->data[i + 1]);
        while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
        SPI_I2S_SendData(SPI2, image->data[i]);
        while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    }

    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) != RESET);
    GPIO_SetBits(CS_PORT, CS_PIN);
}

static bool Is_Gb2312(char ch)
{
    return ((unsigned char)ch >= 0xA1 && (unsigned char)ch <= 0xF7);
}


static void st7789_Draw_Font(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint8_t *model, uint16_t color, uint16_t bg_color)
{
    uint16_t bytes_per_row = (width + 7) / 8;

    st7789_Write_Register(0x2A, (uint8_t[]){(x >> 8) & 0xff, x & 0xff, ((x + width - 1) >> 8) & 0xff, (x + width - 1) & 0xff}, 4);
    st7789_Write_Register(0x2B, (uint8_t[]){(y >> 8) & 0xff, y & 0xff, ((y + height - 1) >> 8) & 0xff, (y + height - 1) & 0xff}, 4);
    st7789_Write_Register(0x2C, NULL, 0);

    GPIO_ResetBits(CS_PORT, CS_PIN);
    GPIO_SetBits(DC_PORT, DC_PIN);

    for (uint16_t row = 0; row < height; row++)
    {
        const uint8_t *row_data = model + row * bytes_per_row;
        for (uint16_t col = 0; col < width; col++)
        {
            uint8_t pixel = row_data[col / 8] & (1 << (7 - col % 8));
            uint16_t pixel_color = pixel ? color : bg_color;
            SPI_I2S_SendData(SPI2, (pixel_color >> 8) & 0xff);
            while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
            SPI_I2S_SendData(SPI2, pixel_color & 0xff);
            while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
        }
    }

    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) != RESET);
    GPIO_SetBits(CS_PORT, CS_PIN);
}

static const uint8_t *ascii_Map_Model(const char ch,const font_t *font)//匹配英文字符
{
	uint16_t bytes_per_row=(font->size/2+7)/8;
	uint16_t bytes_per_char=font->size * bytes_per_row;
	
	if(font->ascii_map)
	{
		const char*map=font->ascii_map;
			do
			{
				if(*map==ch)
				{
					return font->ascii_model +(map-font->ascii_map)*bytes_per_char;  
				}
			}while(*(++map)!='\0');
	}
	else
	{
		return font->ascii_model +(ch - ' ') * bytes_per_char;  
	}
	return NULL;
}

static void st7789_Write_Ascii(uint16_t x, uint16_t y, const char ch, uint16_t color, uint16_t bg_color, const font_t *font)
{
	if(font==NULL)
		return;
	
	  uint16_t fheight = font->size;
    uint16_t fwidth = font->size / 2;
//		if(!in_screen_range(x,y,x+fwidth-1,y+fheight-1))
//		return;
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT || x + fwidth > ST7789_WIDTH || y + fheight > ST7789_HEIGHT)
        return;		
    const uint8_t *fmodel =ascii_Map_Model(ch,font);
		if(fmodel)
    st7789_Draw_Font(x, y, fwidth, fheight, fmodel, color, bg_color);
}

static void st7789_Write_Chinese(uint16_t x, uint16_t y, const char *ch, uint16_t color, uint16_t bg_color, const font_t *font)
{
    if (font == NULL)
        return;

    const font_Chinese_t *c = font->chinese;
    for (; c->name != NULL; c++) // codex说：原来 c += sizeof(font_Chinese_t) 会让指针一次跳过一个数组元素的大小，实际跳过了后面汉字，导致只匹配首/尾字；这里应该是 c++。
    {
        if (strcmp(c->name, ch) == 0)
            break;
    }
    if (c->name == NULL)
        return;

    uint16_t fwidth = font->size;
    uint16_t fheight = font->size;
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT || x + fwidth > ST7789_WIDTH || y + fheight > ST7789_HEIGHT)
    {
        return;
    }

    const uint8_t *fmodel = c->model;
    st7789_Draw_Font(x, y, fwidth, fheight, fmodel, color, bg_color);
}

void st7789_Write_String(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color, const font_t *font)
{
    while (*str)
    {
        // int len = utf8_char_length(str);
        int len = Is_Gb2312(*str) ? 2 : 1;
        if (len <= 0)
        {
            str++;
            continue;
        }
        else if (len == 1)
        {
            st7789_Write_Ascii(x, y, *str, color, bg_color, font);
            str++;
            x += font->size / 2;
        }
        else
        {
            char ch[5] = {0};
            strncpy(ch, str, len);
            st7789_Write_Chinese(x, y, ch, color, bg_color, font);
            str += len;
            x += font->size;
        }
    }
}
