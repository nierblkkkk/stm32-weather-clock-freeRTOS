#include "page.h"
#include "app.h"
#include "board.h"
#include "aht20.h"
#include "FreeRtos.h"
#include "Task.h"
#include "ui.h"
#include "workqueue.h"
static void main_Init(void *pram)
{
	board_Init();//板级功能初始化（初始化延迟、串口、RTC、st7789屏幕封装）
	ui_Init();
	welcome_PageDispaly();//欢迎界面
	wifi_Init();//初始化esp32(包括：恢复出厂设置、设置wifi模式和SNTP地区获取）	
	wifi_Connect_Page();//连接界面
	wifi_WaitConnect();//等待wifi连接界面
	
	main_Page();//主页面
	app_Init();//注册周期任务回调
}
int main(void)
{
	board_Lowlevel_Init();//板级底层初始化（初始化时钟封装）
	workqueue_Init();
	xTaskCreate(main_Init,"main_Init",1024,NULL,9,NULL);
	vTaskStartScheduler();
	
	while(1)
	{
		;
	}
 
} 

	
