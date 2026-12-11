#include "stdio.h"
#include "esp32_at.h"
#include "app.h"
#include "page.h"
#include "stdint.h"
#include "FreeRtos.h"
#include "Task.h"
void wifi_Init(void)//配置esp32通信，联网，sntp（网络校时）配置
{
if(!esp32_At_Init())//检测esp32是否恢复出厂设置，避免上次调用污染
	{
		printf("[AT]Init error!!!\n");
		goto err;
	}
	printf("[AT]Init OK\n");	
	
	if(!esp32_WifiInit())//检测esp32wifi的sation模式
	{
		printf("[WIFI]Init error!!!\n");
		goto err;	
	}
	printf("[WIFI]WIFI Init OK\n");
	
	 if (!esp32_InitSntp())//检测是否拿到了网络对时服务器时间
    {
        printf("[SNTP]InitSntp failed\n");
        goto err;
    }
    printf("[SNTP]Sntp inited\n");	
		
	return;
		
err:
	error_Page_Display("AT Failed");
	while(1);
}

void wifi_WaitConnect(void)
{
	printf("[WIFI] disconnected\n");
	esp32_WifiConnect(WIFI_SSID,WIFI_PASSWORD,NULL); 
	while(1)			
	{
		for(uint32_t t=0;t<10*1000;t+=100)
				{
						vTaskDelay(pdMS_TO_TICKS(500));
						esp32_Wifi_Info_t wifi_Info={0};//获取wifi信息
					
		if (esp32_Wifi_Info(&wifi_Info)	&&wifi_Info.connected)
					{
						printf("[WIFI]WIFI connecting!\n");
            printf("[WIFI]Ssid:	%s,	Bssid:	%s,	Channel:	%d,	Rssi: %d\n",
									wifi_Info.ssid,wifi_Info.bssid,wifi_Info.channel,wifi_Info.rssi);
						return;			
					}
				}
	printf("[WIFI]WIFI Connected Timeout!!!\n");
	error_Page_Display("wrieless Connect Failed");
	while(1)
	{
		;
	}
	}
}
