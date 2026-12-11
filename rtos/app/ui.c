#include "ui.h"
#include "FreeRtos.h"
#include "Task.h"
#include "semphr.h"
#include "st7789.h"
#include "stdint.h"
#include "queue.h"//队列头文件
#include "font.h"
#include "image_tv.h"
#include "stdio.h"
#include "string.h"

static QueueHandle_t ui_Queue;
typedef enum//UI行为有这三个枚举类型
{
	UI_FILL_COLOR,
	UI_DRAW_IMAGE,
	UI_WRITE_STRING,
}ui_Action_t;

typedef struct//ui信息的结构体（内涵ui行为和参数）
{
	ui_Action_t action;
	union//联合体，公用一个内存
	{
//填充颜色的参数（ui_Fill_Color）
		struct
		{
			uint16_t x1;
			uint16_t y1; 
			uint16_t x2;
			uint16_t y2;
			uint16_t color;
		}fill_Color_t;
//画图片的参数（ui_Draw_Image）
		struct
		{
			uint16_t x;
			uint16_t y;
			const image_t *image;
		}draw_Image_t;
//写字符串的参数（ui_Write_String）
		struct
		{
			uint16_t x;
			uint16_t y;
			const char *str;
			uint16_t color;
			uint16_t bg_color;
			const font_t *font;
		}write_String_t;
	};	
}ui_Message_t;

static void ui_Func(void *pram)
{
	st7789_Init();//因为st7789和esp32初始化都慢，可以将delay时间互相占用，节约时间
	while(1)
	{
		ui_Message_t ui_msg;
		xQueueReceive(ui_Queue,&ui_msg,portMAX_DELAY);//参数1是要指定从哪一个队列获取数据\
																								参数2是将这些数据放在哪？					\
																								参数3是超时时间
		
		switch(ui_msg.action)//不同事件触发的不同函数
		{
			case UI_FILL_COLOR:
				st7789_Fill_Color(ui_msg.fill_Color_t.x1,ui_msg.fill_Color_t.y1,
											ui_msg.fill_Color_t.x2,ui_msg.fill_Color_t.y2,ui_msg.fill_Color_t.color);
				break;
			case UI_DRAW_IMAGE:
				st7789_Draw_Image(ui_msg.draw_Image_t.x,ui_msg.draw_Image_t.y,ui_msg.draw_Image_t.image);
				break;
			case UI_WRITE_STRING:
				st7789_Write_String(ui_msg.write_String_t.x,ui_msg.write_String_t.y,
														ui_msg.write_String_t.str,ui_msg.write_String_t.color,
														ui_msg.write_String_t.bg_color,ui_msg.write_String_t.font);
			vPortFree((void*)ui_msg.write_String_t.str);
				break;
			default:
				printf("UI IS NOT EXISTED!");
				break;
		}
	}																							
}
void ui_Init(void)
{	
	ui_Queue=xQueueCreate(16,sizeof(ui_Message_t));
	configASSERT(ui_Queue);
	xTaskCreate(ui_Func,"UI",1024,NULL,8,NULL);
}

void ui_Fill_Color(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
	ui_Message_t ui_msg;
	ui_msg.action=UI_FILL_COLOR;//返回事件
	
	ui_msg.fill_Color_t.x1=x1;
	ui_msg.fill_Color_t.y1=y1;
	ui_msg.fill_Color_t.x2=x2;
  ui_msg.fill_Color_t.y2=y2;
	ui_msg.fill_Color_t.color=color;
	
	xQueueSend(ui_Queue,&ui_msg,0);
}
void ui_Draw_Image(uint16_t x, uint16_t y, const image_t *image)
{
	ui_Message_t ui_msg;
	ui_msg.action=UI_DRAW_IMAGE;//返回事件
	
	ui_msg.draw_Image_t.x=x;
	ui_msg.draw_Image_t.y=y;
	ui_msg.draw_Image_t.image=image;
	
	xQueueSend(ui_Queue,&ui_msg,0);
}
void ui_Write_String(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color, const font_t *font)
{
	//str是指针，不像fill_color和draw image数字，传给133行的只是地址，不是真正的数据，因此需要把数据传给133
	//通过申请一个内存，将数据存进去，让ui_func自己读
	ui_Message_t ui_msg;
	ui_msg.action=UI_WRITE_STRING;//返回事件
	char*pstr=pvPortMalloc(strlen(str)+1);
	
	if(pstr==NULL)
	{
		printf("ui write sring malloc failed: %s",str);
		return ;
	}
	strcpy(pstr,str);	
	ui_msg.write_String_t.x=x;
	ui_msg.write_String_t.y=y;
	ui_msg.write_String_t.str=pstr;
  ui_msg.write_String_t.color=color;
	ui_msg.write_String_t.bg_color=bg_color;
	ui_msg.write_String_t.font=font;
	
 if (xQueueSend(ui_Queue, &ui_msg, 0) != pdPASS) //如果   
    {
        vPortFree(pstr);                                
        printf("[UI]queue full, drop: %s\n", str);
    }	
}
