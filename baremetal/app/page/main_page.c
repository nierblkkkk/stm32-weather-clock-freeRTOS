#include "st7789.h"
#include "font.h"
#include "image_tv.h"
#include "page.h"
#include "app.h"
#include "string.h"
#include "stdint.h"
#include "stdio.h"
#include "rtc.h"
static const uint16_t color_bg=mkcolor(255,255,255);
static const uint16_t color_inner_bg=mkcolor(255,255,255);
static const uint16_t color_outdoor_bg=mkcolor(136,217,234);
void main_Page(void)
{
	st7789_Fill_Color(0,0,ST7789_WIDTH-1,ST7789_HEIGHT-1,color_bg);//清屏
	do
	{
		st7789_Fill_Color(15,15,224,154,color_inner_bg);
		//wifi图标
		st7789_Draw_Image(23,20,&image_iconwifi); 
		main_Page_Redraw_Ssid(WIFI_SSID);
		//wifi时间
		st7789_Write_String(25,45,"--:--",mkcolor(51,204,43),color_inner_bg,&font76_maple_bold);
		//日期
		st7789_Write_String(35,130,"----/--/- 星期五",mkcolor(51,204,43),color_inner_bg,&font20_maple_bold);
	}
	while(0);
	
	do
		{ 

		st7789_Fill_Color(15,165,114,304,color_inner_bg);
		st7789_Write_String(19,170,"室内环境",mkcolor(0,0,0),color_inner_bg,&font20_maple_bold);
		st7789_Write_String(86,191,"C",mkcolor(0,0,0),color_inner_bg,&font32_maple_bold);
		st7789_Write_String(91,262,"%",mkcolor(0,0,0),color_inner_bg,&font32_maple_bold);
		main_Page_Redraw_Inner_Temperture(999.9f);
		main_Page_Redraw_Humidity(999.9f);
		}
	while(0);
	
	do
		{		
		st7789_Fill_Color(125,165,224,304,color_outdoor_bg);
		st7789_Write_String(192,189,"C",mkcolor(0,0,0),color_outdoor_bg,&font32_maple_bold);
		st7789_Draw_Image(125,256,&image_wenduji);
		main_Page_Redraw_City("桂林");		
		main_Page_Redraw_Outdoor_Temperture(999.9f);
		main_Page_Redraw_Outdoor_Weather_Icon(-1);//默认图标
		}
		while(0);

//	st7789_Write_String(56,238,"天气时钟",mkcolor(106,180,100),color_bg,&font32_maple_bold);
//	st7789_Write_String(60,280,"loading...",mkcolor(0,0,0),color_bg,&font24_maple_bold);//英文占半宽，因此10*24=240,240/2=120,120/2=60  codex说：白底上用白色文字看不见，改为黑色。

} 

void main_Page_Redraw_Ssid(const char *ssid)
{
	char str[21];
	snprintf(str,sizeof(str),"%20s",ssid);
	st7789_Write_String(50,23,ssid,mkcolor(0,0,0),color_inner_bg,&font16_maple_bold);
}

void main_Page_Redraw_Time(rtc_Time_t *time)
{
	char str[6];
	char jump=(time->second%2==0) ? ':':' ';
	snprintf(str,sizeof(str),"%02u%c%02u",time->hour,jump,time->minute);
	//wifi ssid
	st7789_Write_String(25,45,str,mkcolor(51,204,43),color_inner_bg,&font76_maple_bold);
}

void main_Page_Redraw_Date(rtc_Time_t *date)
{
	char str[18];
	
	snprintf(str,sizeof(str),"%04u/%02u/%02u 星期%s",date->year,date->month,date->day,
	date->weekday ==1	?	"一":
	date->weekday ==2	?	"二":
	date->weekday ==3	?	"三":
	date->weekday ==4	?	"四":
	date->weekday ==5	?	"五":
	date->weekday ==6	?	"六":
	date->weekday ==7	?	"七":"X");
	//wifi ssid
	st7789_Write_String(35,130,str,mkcolor(51,204,43),color_inner_bg,&font20_maple_bold);
}

void main_Page_Redraw_Inner_Temperture(float temperture)
{
	char str[8]={'-','-'};
	if(temperture> -10.0f &&temperture<=100.0f)
		snprintf(str,sizeof(str),"%d",(int)(temperture+0.5f));
	st7789_Write_String(30,192,str,mkcolor(0,0,0),color_inner_bg,&font54_maple_bold_sem);//????为什么不改成str
}

void main_Page_Redraw_Outdoor_Temperture(float temperture)
{
	char str[8]={'-','-'};
	if(temperture> -10.0f &&temperture<=100.0f)
		snprintf(str,sizeof(str),"%d",(int)(temperture+0.5f));
		st7789_Write_String(135,186,str,mkcolor(0,0,0),color_outdoor_bg,&font54_maple_bold);
}

void main_Page_Redraw_Humidity(float humidity)
{
	char str[8]={'9','9'};
	if(humidity> 0.0f &&humidity<=99.99f)
		snprintf(str,sizeof(str),"%d",(int)(humidity+0.5f));
	st7789_Write_String(28,239,str,mkcolor(0,0,0),color_inner_bg,&font64_maple_bold);

}

void main_Page_Redraw_City(const char *city)
{
	char str[9];
		snprintf(str,sizeof(str),"%s",city);
	st7789_Write_String(28,239,str,mkcolor(0,0,0),color_inner_bg,&font64_maple_bold);//这个是什么？为什么和温度位置一样？
	st7789_Write_String(127,170,"桂林",mkcolor(0,0,0),color_outdoor_bg,&font20_maple_bold);
}

void main_Page_Redraw_Outdoor_Weather_Icon(const int code)
{
	const image_t *icon;
	if(code==0||code==2||code==38)														//早上
		icon=&image_taiyang;
	else if(code==1||code==3)																	//夜晚
		icon=&image_yueliang;
	else if(code==4) 																					//多云
		icon=&image_duoyun;
	else if(code==21||code==22||code==23||code==24||code==25) //下雪
		icon=&image_xiaxue;
	else if(code==10||code==11||code==13||code==14||code==15||code==16)
		icon=&image_iconxiayu;																	//下雨
	else if(code==30)
		icon=&image_iconwu;																			//雾霾
	else																											//未匹配
		icon=&image_iconna;
	st7789_Draw_Image(175,256,icon); 
}
