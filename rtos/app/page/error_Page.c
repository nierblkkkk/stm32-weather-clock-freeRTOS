#include "page.h"
#include "stdint.h"
#include "string.h"
#include "ui.h"


void error_Page_Display(const char *mag)
{
	const uint16_t color_bg=mkcolor(0,0,0);
	ui_Fill_Color(0,0,UI_WIDTH-1,UI_HEIGHT-1,color_bg);//清屏
	ui_Draw_Image(30,32,&image_error); 
	
	uint16_t startx=0;//字母起始位置x
	int len=strlen(mag)*font20_maple_bold.size/2;//除以2的原因是英文字母是半宽
	if(len<UI_WIDTH)
	startx=(UI_WIDTH-len+1)/2;
	ui_Write_String(startx,236,mag,mkcolor(255,255,0),color_bg,&font20_maple_bold);

}
