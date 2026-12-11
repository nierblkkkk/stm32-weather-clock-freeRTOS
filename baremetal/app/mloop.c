#include "stdint.h"
#include "stdbool.h"
#include "string.h"
#include "stdio.h"
#include "page.h"
#include "app.h"
#include "delay.h"
#include "esp32_at.h"
#include "rtc.h"
#include "weather.h"
#include "aht20.h"


#define  MILLIONSECOND(x)   (x)
#define  SECONDS(x)          MILLIONSECOND((x)*1000) 
#define	 MIUNTES(x)          SECONDS((x)*60)
#define	 HOURS(x)						 MIUNTES((x)*60)
#define	 DAYS(x)             HOURS((x)*24)

#define time_sync_interval		  DAYS(1)		
#define wifi_update_interval	  SECONDS(5)
#define time_update_interval	  SECONDS(1)
#define inner_update_interval  SECONDS(3)
#define outdoor_update_interval SECONDS(1)

static uint32_t time_sync_delay;
static uint32_t wifi_update_delay;
static uint32_t time_update_delay;
static uint32_t inner_update_delay;
static uint32_t outdoor_update_delay;

static void time_Sync(void)//网页时间刷屏设置
{
	if(time_sync_delay>0)
		return;
		time_sync_delay=time_sync_interval;

		esp32_Time_t esp32_date={0};
		if(!esp32_GetSntpTime(&esp32_date))
		{
			printf("[SNTP]get time failed\n");
			time_sync_delay=SECONDS(5);
			return;
		}
		if(esp32_date.year <2020)
		{
			printf("[SNTP]get year failed\n");
			time_sync_delay=SECONDS(5);
			return;
		}
		printf("[SNTP]sync time: %04u-%02u-%02u %02u:%02u:%02u	(%d)\n",
		esp32_date.year,esp32_date.month,esp32_date.day,
		esp32_date.hour,esp32_date.minute,esp32_date.second,esp32_date.weekday);   

		rtc_Time_t rtc_date={0};
		rtc_date.year=esp32_date.year;
		rtc_date.month=esp32_date.month;
		rtc_date.day=esp32_date.day; 
		rtc_date.weekday=esp32_date.weekday; 
		rtc_date.hour=esp32_date.hour; 
		rtc_date.minute=esp32_date.minute; 
		rtc_date.second=esp32_date.second;
		rtc_SetTime(&rtc_date);
 
		time_update_delay=10;  
}
	
static void wifi_Update(void)//wifi刷屏设置
{
	static esp32_Wifi_Info_t last_info={0};
	
	if(wifi_update_delay>0)
		return;
	
		wifi_update_delay=wifi_update_interval;
	
	esp32_Wifi_Info_t info={0};
	if(!esp32_Wifi_Info(&info))
	{
		printf("[AT]wifi info get failed\n");
		return;	
	}
	
	if(memcmp(&info,&last_info,sizeof(esp32_Wifi_Info_t))==0) //判断当前wifi是否和5秒前的wifi一致
	{
		return;
	}
	
	if(last_info.connected==info.connected)//判断当前和之前的连接状态
	{
		return;
	}		
	if(info.connected)//如果已连接，就打印信息
	{
		printf("[WIFI]connected to %s\n",info.ssid);
		printf("[WIFI]SSID:%s,BSSID:%s,Channel:%d,RSSI:%d\n",
		info.ssid,info.bssid,info.channel,info.rssi);
		main_Page_Redraw_Ssid(info.ssid);  
	}	
	else//断连情况
	{
		printf("[WIFI]disconnected from %s\n",last_info.ssid);
		main_Page_Redraw_Ssid("wifi lost"); 
	}
	
	memcpy(&last_info,&info,sizeof(esp32_Wifi_Info_t));
}

static void time_Update(void)//时间刷屏设置
{

	static rtc_Time_t last_time={0};
	rtc_Time_t time={0};

	if(time_update_delay>0)
		return;
	time_update_delay=time_update_interval;

	rtc_Get_Time(&time);
	if(memcmp(&time,&last_time,sizeof(rtc_Time_t))==0)
	{
		return;//直接跳出time_Update()这个函数，下面的重绘不执行
	}
	memcpy(&last_time,&time,sizeof(rtc_Time_t)); 
	main_Page_Redraw_Time(&time);
	main_Page_Redraw_Date(&time);
	
//===== 原代码（已注释保留，方便对比）=====
//	static rtc_Time_t last_time={0};
//	rtc_Get_Time(&last_time);
//	time_update_delay=time_update_interval;
//	rtc_Time_t time={0};
//	rtc_Get_Time(&time);
//	if(memcmp(&time,&last_time,sizeof(rtc_Time_t))==0)
//	{
//		return;
//	}
//	memcpy(&last_time,&time,sizeof(rtc_Time_t)); 
//	main_Page_Redraw_Time(&time);
//	main_Page_Redraw_Date(&time);

}

static void inner_Update(void)//室内温湿度刷屏设置
{
	static float last_temperature,last_humidity;
	if(inner_update_delay>0)
		return;
		inner_update_delay=inner_update_interval;
	
	if(!aht20_start_measurement())
	{
		printf("[AHT20]start measurement failed\n");
		return;
	}
		if(!aht20_wait_measurement())
	{
		printf("[AHT20]wait measurement failed\n");
		return;
	}
	float temperature=0.0f,humidity=0.0f;
		if(!aht20_read_measurement(&temperature,&humidity))
	{
		printf("[AHT20]read measurement failed\n");
		return;
	}
	if(temperature==last_temperature||humidity==last_humidity)
	{
		return;
	}		
	last_humidity=humidity;
	last_temperature=temperature;
	
	printf("		[AHT20],Temperture:%1f,	Humidity:%1f\n",temperature,humidity);
	main_Page_Redraw_Inner_Temperture(temperature);
	main_Page_Redraw_Humidity(humidity); 
}

static void outdoor_Update(void)//室外温度刷屏设置
{
	static esp32_Wifi_Info_t last_weather={0};
	if(outdoor_update_delay>0)
		return;
	outdoor_update_delay=outdoor_update_interval;
	weather_info_t weather={0};
	const	char *weather_url="https://api.seniverse.com/v3/weather/now.json?key=SwhJsjVyjhqqWnmw4&location=WKQRV6P6WM81&language=en&unit=c";
	const char *response=esp32_GetHttp(weather_url);
	if(response ==NULL)
	{
		printf("[WEALTH]http failed\n");
		return;
	}
	if(!parse_Seniverse_Response(response,&weather))		
	{
		printf("[WEALTH]parse failed\n");
		return;
	}
	if(memcmp(&weather,&last_weather,sizeof(weather_info_t))==0)
	{
		return;
	}
	memcpy(&last_weather,&weather,sizeof(weather_info_t));
	printf("[WEATHER]%s,	%s,	%.1f\n",weather.city,weather.weather,weather.temperature);

	main_Page_Redraw_Outdoor_Temperture(weather.temperature);
	main_Page_Redraw_Outdoor_Weather_Icon(weather.weather_code); 
}

static void delay_Periodic_Callback(void)//回调函数
{

	
	if(wifi_update_delay>0)
		wifi_update_delay--;
	
	if(time_update_delay>0)
		time_update_delay--;
	
	if(inner_update_delay>0)
		inner_update_delay--;
	
	if(outdoor_update_delay>0)
		outdoor_update_delay--;
}

void main_Loop_Init(void)
{
	delay_Register_Periodic_Callback(delay_Periodic_Callback);

}
void main_Loop(void)
{
	time_Sync();//获取系统时间
	wifi_Update();//wifi状态更新
	time_Update();
	inner_Update();//室内温度更新
	outdoor_Update();//室外温度更新
} 


