#include "st7789.h"
#include "font.h"
#include "image_tv.h"
#include "page.h"
void welcome_PageDispaly(void)
{
	const uint16_t color_bg=mkcolor(255,255,255);
	st7789_Fill_Color(0,0,ST7789_WIDTH-1,ST7789_HEIGHT-1,color_bg);//清屏
	st7789_Draw_Image(33,33,&image_welcome); 
	st7789_Write_String(40,200,"唐潮嵌入式",mkcolor(228,172,18),color_bg,&font32_maple_bold);
	st7789_Write_String(56,238,"天气时钟",mkcolor(106,180,100),color_bg,&font32_maple_bold);
	st7789_Write_String(60,280,"loading...",mkcolor(0,0,0),color_bg,&font24_maple_bold);//英文占半宽，因此10*24=240,240/2=120,120/2=60  codex说：白底上用白色文字看不见，改为黑色。

} 
