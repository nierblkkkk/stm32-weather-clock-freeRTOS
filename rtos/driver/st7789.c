#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "stm32f4xx.h"
#include "FreeRtos.h"
#include "Task.h"
#include "st7789.h"
#include "semphr.h"
#include "st7789.h"
#include "ui.h"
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

static SemaphoreHandle_t st7789_W_Semapho;//创建信号量

void st7789_IO_Init(void)
{
		GPIO_SetBits(GPIOE, GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5);
		GPIO_ResetBits(BL_PORT,BL_PIN);
	
		GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOE, &GPIO_InitStructure);
	
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource13, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource2, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource3, GPIO_AF_SPI2);

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
}
    
void st7789_SPI_Init(void)
{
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
}

void st7789_DMA_Init(void)
{
		DMA_InitTypeDef DMA_InitStruct;
		DMA_StructInit(&DMA_InitStruct);
		DMA_InitStruct.DMA_Channel=DMA_Channel_0;
		DMA_InitStruct.DMA_PeripheralBaseAddr=(uint32_t)&SPI2->DR;//(应该是0x10)DR地址；因为->的优先级比&高，所以这样写没问题
		DMA_InitStruct.DMA_DIR=DMA_DIR_MemoryToPeripheral;
		DMA_InitStruct.DMA_PeripheralInc=DMA_PeripheralInc_Disable;
		DMA_InitStruct.DMA_PeripheralDataSize=DMA_PeripheralDataSize_HalfWord;//传输16个比特
		DMA_InitStruct.DMA_MemoryDataSize=DMA_MemoryDataSize_HalfWord;//
		DMA_InitStruct.DMA_Mode=DMA_Mode_Normal;
		DMA_InitStruct.DMA_Priority=DMA_Priority_VeryHigh;
		DMA_InitStruct.DMA_FIFOMode=DMA_FIFOMode_Enable;
		DMA_InitStruct.DMA_FIFOThreshold=DMA_FIFOThreshold_Full;
		DMA_InitStruct.DMA_MemoryBurst=DMA_MemoryBurst_INC8;
		DMA_InitStruct.DMA_PeripheralBurst=DMA_PeripheralBurst_Single;
		DMA_ITConfig(DMA1_Stream4,DMA_IT_TC,ENABLE);
		DMA_Init(DMA1_Stream4,&DMA_InitStruct);
}

void st7789_INT_Init(void)
{
	NVIC_InitTypeDef  NVIC_InitStruct;
		NVIC_InitStruct.NVIC_IRQChannel =DMA1_Stream4_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority =5;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority =0;
	NVIC_InitStruct.NVIC_IRQChannelCmd =ENABLE;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_SetPriority(DMA1_Stream4_IRQn,5);//不懂为什么上面优先级配置失败，得手动设置优先级
}

void st7789_Init(void)
{
		st7789_W_Semapho=xSemaphoreCreateBinary();//信号量变成二值信号量 
		configASSERT(st7789_W_Semapho);//判断创建是否成功，如果为NULL，则不会往下

    st7789_SPI_Init();
		st7789_DMA_Init();
		st7789_INT_Init();
		st7789_IO_Init();
		st7789_Init_Display();
}

static void st7789_Write_Register(uint8_t reg, uint8_t data[], uint16_t length)
{
		SPI_DataSizeConfig(SPI2,SPI_DataSize_8b);//当一个一个字节写的时候，配置为8比特
    GPIO_ResetBits(CS_PORT, CS_PIN);
    GPIO_ResetBits(DC_PORT, DC_PIN);
	
    SPI_SendData(SPI2, reg);
    while (SPI_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    while (SPI_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) != RESET);
    GPIO_SetBits(DC_PORT, DC_PIN); // Data mode
	
    for (uint16_t i = 0; i < length; i++)
    {
        SPI_SendData(SPI2, data[i]);		
        while (SPI_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    }
    while (SPI_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) != RESET);
    GPIO_SetBits(CS_PORT, CS_PIN);
}

static void st7789_DMA_Gram(uint8_t data[], uint32_t length,bool singlecolor)
{
	SPI_DataSizeConfig(SPI2,SPI_DataSize_16b);//当用到DMA写的时候，配置为16比特
	GPIO_ResetBits(CS_PORT, CS_PIN);
  GPIO_SetBits(DC_PORT, DC_PIN);
	length >>=1;
	do
	{
		uint32_t chunk_size=length<65535 ?length:65535;
		DMA_InitTypeDef DMA_InitStruct;
		DMA_StructInit(&DMA_InitStruct);
		
//		DMA_InitStruct.DMA_Memory0BaseAddr=(st7789nt32_t)data;
		DMA1_Stream4->M0AR=(uint32_t)data;		
		
//		DMA_InitStruct.DMA_BufferSize =chunk_size;
		DMA1_Stream4->NDTR=chunk_size;//搬运次数
		
//		DMA_InitStruct.DMA_MemoryInc =singlecolor ?DMA_MemoryInc_Disable :DMA_MemoryInc_Enable;
		if(singlecolor)  {DMA1_Stream4->CR&=~DMA_SxCR_MINC;}//和0与，一定为0
		else             {DMA1_Stream4->CR|=DMA_SxCR_MINC;}//和1置位，一定为1
		
		DMA_Cmd(DMA1_Stream4,ENABLE);
//		SPI_I2S_DMACmd(SPI2,SPI_I2S_DMAReq_Tx,ENABLE);
				
//		while(DMA_GetFlagStatus(DMA1_Stream4,DMA_FLAG_TCIF4)==RESET);
//		DMA_ClearFlag(DMA1_Stream4,DMA_FLAG_TCIF4);
		xSemaphoreTake(st7789_W_Semapho,portMAX_DELAY);//st7789_W_Semapho等待DMA传完，传完（389）发通知
		
		length-=chunk_size;
		if(!singlecolor)   {data+=chunk_size*2;}//只有不为单一颜色，即大于65535进入第二次或更多循环时，才会把data相加，避免数据丢失
		}while(length >0);
	
	while(SPI_GetFlagStatus(SPI2,SPI_FLAG_BSY)==SET);
	GPIO_SetBits(CS_PORT,CS_PIN);
}

static void st7789_Reset(void)
{
    GPIO_ResetBits(RESET_PORT, RESET_PIN);
    vTaskDelay(pdMS_TO_TICKS(1));
    GPIO_SetBits(RESET_PORT, RESET_PIN);
    vTaskDelay(pdMS_TO_TICKS(20));
}

void st7789_Init_Display(void)
{
		GPIO_ResetBits(CS_PORT, CS_PIN);
    GPIO_SetBits(DC_PORT, DC_PIN);
    vTaskDelay(pdMS_TO_TICKS(10));
    st7789_Reset();

    st7789_Write_Register(0x11, NULL, 0); // Sleep out
    vTaskDelay(pdMS_TO_TICKS(5));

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

    st7789_Fill_Color(0, 0, UI_WIDTH - 1, UI_HEIGHT - 1, 0x0000); // Clear screen with black color
    st7789_set_backlight(true); // Turn on backlight
}

void st7789_set_backlight(bool on)
{
    GPIO_WriteBit(BL_PORT, BL_PIN, on ? Bit_SET : Bit_RESET);
}

void st7789_Fill_Color(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    if (x1 >= UI_WIDTH || y1 >= UI_HEIGHT || x2 >= UI_WIDTH || y2 >= UI_HEIGHT || x1 > x2 || y1 > y2)
    {
        return; // Out of bounds
    }

    uint32_t pixels = (x2 - x1 + 1) * (y2 - y1 + 1);//像素点
    st7789_DMA_Gram((uint8_t*)&color,pixels*2,true);
}

void st7789_Draw_Pixel(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= UI_WIDTH || y >= UI_HEIGHT)
    {
        return; // Out of bounds
    }

    st7789_Write_Register(0x2A, (uint8_t[]){(x >> 8) & 0xff, x & 0xff, (x >> 8) & 0xff, x & 0xff}, 4); // Column address set
    st7789_Write_Register(0x2B, (uint8_t[]){(y >> 8) & 0xff, y & 0xff, (y >> 8) & 0xff, y & 0xff}, 4); // Row address set
    st7789_Write_Register(0x2C, NULL, 0); // Memory write

    GPIO_ResetBits(CS_PORT, CS_PIN);
    GPIO_SetBits(DC_PORT, DC_PIN);

    SPI_I2S_SendData(SPI2, (color >> 8) & 0xff);
    while (SPI_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(SPI2, color & 0xff);
    while (SPI_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);

    while (SPI_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) != RESET);
    GPIO_SetBits(CS_PORT, CS_PIN);
}

void st7789_Draw_Image(uint16_t x, uint16_t y, const image_t *image)
{
    if (x >= UI_WIDTH || y >= UI_HEIGHT || x + image->width > UI_WIDTH || y + image->height > UI_HEIGHT)
    {
        return;
    }

    st7789_Write_Register(0x2A, (uint8_t[]){(x >> 8) & 0xff, x & 0xff, ((x + image->width - 1) >> 8) & 0xff, (x + image->width - 1) & 0xff}, 4);
    st7789_Write_Register(0x2B, (uint8_t[]){(y >> 8) & 0xff, y & 0xff, ((y + image->height - 1) >> 8) & 0xff, (y + image->height - 1) & 0xff}, 4);
    st7789_Write_Register(0x2C, NULL, 0);
		st7789_DMA_Gram((uint8_t *)image->data,image->width * image->height * 2,false);
}

static bool Is_Gb2312(char ch)
{
    return ((unsigned char)ch >= 0xA1 && (unsigned char)ch <= 0xF7);
}


static void st7789_Draw_Font(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint8_t *model, uint16_t color, uint16_t bg_color)
{
    uint16_t bytes_per_row = (width + 7) / 8;		
		static uint8_t buff[72*72*2];
		uint8_t *pbuff=buff;
		
		for (uint16_t row = 0; row < height; row++)
    {
        const uint8_t *row_data = model + row * bytes_per_row;
        for (uint16_t col = 0; col < width; col++)
        {
            uint8_t pixel = row_data[col / 8] & (1 << (7 - col % 8));
            uint16_t pixel_color = pixel ? color : bg_color;
            *pbuff++=pixel_color&0xff;//0xff为1111 1111为8位，而pixel_color是16位，0xff要高位补0因此就把pixel_color高位清零
						*pbuff++=(pixel_color>>8)&0xff;
        }
    }
		st7789_Write_Register(0x2A, (uint8_t[]){(x >> 8) & 0xff, x & 0xff, ((x + width - 1) >> 8) & 0xff, (x + width - 1) & 0xff}, 4);
    st7789_Write_Register(0x2B, (uint8_t[]){(y >> 8) & 0xff, y & 0xff, ((y + height - 1) >> 8) & 0xff, (y + height - 1) & 0xff}, 4);
    st7789_Write_Register(0x2C, NULL, 0);
		st7789_DMA_Gram(buff,pbuff-buff,false);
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
    if (x >= UI_WIDTH || y >= UI_HEIGHT || x + fwidth > UI_WIDTH || y + fheight > UI_HEIGHT)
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
    for (; c->name != NULL; c++) // 原来 c += sizeof(font_Chinese_t) 会让指针一次跳过一个数组元素的大小，实际跳过了后面汉字，导致只匹配首/尾字；这里应该是 c++。
    {
        if (strcmp(c->name, ch) == 0)
            break;
    }
    if (c->name == NULL)
        return;

    uint16_t fwidth = font->size;
    uint16_t fheight = font->size;
    if (x >= UI_WIDTH || y >= UI_HEIGHT || x + fwidth > UI_WIDTH || y + fheight > UI_HEIGHT)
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

void DMA1_Stream4_IRQHandler(void)
{
	if(DMA_GetITStatus(DMA1_Stream4,DMA_IT_TCIF4)==SET)//标志位不是DMA_IT_TC,,而是DMA_IT_TCIFX
	{
		BaseType_t pxHigherPriorityTaskWoken=pdFALSE;
		xSemaphoreGiveFromISR(st7789_W_Semapho,&pxHigherPriorityTaskWoken);//DMA传完就会发通知
		portYIELD_FROM_ISR(pxHigherPriorityTaskWoken);
		DMA_ClearITPendingBit(DMA1_Stream4,DMA_IT_TCIF4);
	}
	
}
