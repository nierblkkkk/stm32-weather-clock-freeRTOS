#include "page.h"
#include "stdint.h"
#include "st7789.h"
#include "string.h"
#include "app.h"
#include "font.h"
#include "image_tv.h"

void wifi_Connect_Page(void)
{
	static const char	*ssid=WIFI_SSID;
	uint16_t startx=0;
	int len=strlen(ssid)*font24_maple_bold.size/2;
	if(startx<ST7789_WIDTH)
	startx=(ST7789_WIDTH-len+1)/2;

	const uint16_t color_bg=mkcolor(0,0,0);
	st7789_Fill_Color(0,0,ST7789_WIDTH-1,ST7789_HEIGHT-1,color_bg);//清屏
	st7789_Draw_Image(28,21,&image_wifi); 
	st7789_Write_String(88,201,"WIFI",mkcolor(231,64,100),color_bg,&font32_maple_bold);
	st7789_Write_String(startx,238,"nierblk",mkcolor(231,64,100),color_bg,&font24_maple_bold);
	st7789_Write_String(90,286,"连接中",mkcolor(78,137,248),color_bg,&font20_maple_bold);

}
