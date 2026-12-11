#include "page.h"
#include "app.h"
#include "board.h"
#include "aht20.h"
int main(void)
{
	board_Lowlevel_Init();//板级底层初始化（初始化时钟封装）
	board_Init();//板级功能初始化（初始化延迟、串口、RTC、st7789屏幕封装）
//	i2c_test_start();
	welcome_PageDispaly();//欢迎界面
	
	wifi_Init();//初始化esp32(包括：恢复出厂设置、设置wifi模式和SNTP地区获取）	
	wifi_Connect_Page();//连接界面
	wifi_WaitConnect();//等待wifi连接界面

	main_Loop_Init();//注册周期任务回调
	main_Page();//主页面
 while (1)
    {
		main_Loop();//周期性刷屏（wifi连接状态，时间日期数据、室内温湿度数据和室外温度和天气）	
		}
} 

	
