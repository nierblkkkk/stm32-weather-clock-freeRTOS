#include "stdint.h"
#include "stdbool.h"
#include "string.h"
#include "stdio.h"
#include "page.h"
#include "app.h"
#include "esp32_at.h"
#include "rtc.h"
#include "weather.h"
#include "aht20.h"
#include "FreeRtos.h"
#include "Task.h"
#include "timers.h"
#include "workqueue.h"
#define  MILLIONSECOND(x)   (x)
#define  SECONDS(x)          MILLIONSECOND((x)*1000) 
#define	 MIUNTES(x)          SECONDS((x)*60)
#define	 HOURS(x)						 MIUNTES((x)*60)
#define	 DAYS(x)             HOURS((x)*24)

#define time_sync_interval		  HOURS(1)		
#define wifi_update_interval	  SECONDS(5)
#define time_update_interval	  SECONDS(1)
#define inner_update_interval  SECONDS(3)
#define outdoor_update_interval SECONDS(1)

#define mloop_EVE_TIME_SYNC     					(1<<0)
#define mloop_EVE_WIFI_UPDATE   					(1<<1)
#define mloop_EVE_INNER_UPDATE    				(1<<2)
#define mloop_EVE_OUTDOOR_UPDATE    			(1<<3)
#define mllop_EVE_ALL											(mloop_EVE_TIME_SYNC |\
                                           mloop_EVE_WIFI_UPDATE|\
                                           mloop_EVE_INNER_UPDATE |\
                                           mloop_EVE_OUTDOOR_UPDATE) 

//句柄
static TimerHandle_t TIMER_Time_Sync;
static TimerHandle_t TIMER_Wifi_Update;
static TimerHandle_t TIMER_Time_Update;
static TimerHandle_t TIMER_Inner_Update;
static TimerHandle_t TIMER_Outdoor_Update;

static void time_Sync(void)//网页时间刷屏设置
{
		rtc_Time_t rtc_date={0};
		uint32_t restart_Time=time_sync_interval;
		esp32_Time_t esp32_date={0};
		if(!esp32_GetSntpTime(&esp32_date))
		{
			printf("[SNTP]get time failed\n");
			vTaskDelay(pdMS_TO_TICKS(5));
			restart_Time=SECONDS(5);
			goto err;
		}
		if(esp32_date.year <2020)
		{
			printf("[SNTP]get year failed\n");
			vTaskDelay(pdMS_TO_TICKS(5));
			restart_Time=SECONDS(5);
			goto err;
		}
		printf("[SNTP]sync time: %04u-%02u-%02u %02u:%02u:%02u	(%d)\n",
		esp32_date.year,esp32_date.month,esp32_date.day,
		esp32_date.hour,esp32_date.minute,esp32_date.second,esp32_date.weekday);   

		rtc_date.year=esp32_date.year;
		rtc_date.month=esp32_date.month;
		rtc_date.day=esp32_date.day; 
		rtc_date.weekday=esp32_date.weekday; 
		rtc_date.hour=esp32_date.hour; 
		rtc_date.minute=esp32_date.minute; 
		rtc_date.second=esp32_date.second;
		rtc_SetTime(&rtc_date);		
//失败处理
err:
xTimerChangePeriod(TIMER_Time_Sync,pdMS_TO_TICKS(restart_Time),0);//重启定时器,相当于自动启动，因此TIMER_Time_Sync不需要自己xtaskstart

}
	
static void wifi_Update(void)//wifi刷屏设置
{
	static esp32_Wifi_Info_t last_info={0};
	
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

	rtc_Get_Time(&time);
	if(memcmp(&time,&last_time,sizeof(rtc_Time_t))==0)
	{
		return;//直接跳出time_Update()这个函数，下面的重绘不执行
	}
	memcpy(&last_time,&time,sizeof(rtc_Time_t)); 
	main_Page_Redraw_Time(&time);
	main_Page_Redraw_Date(&time);
}

static void inner_Update(void)//室内温湿度刷屏设置
{
	static float last_temperature,last_humidity;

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
	
	printf("   [AHT20],Temperture:%1f,	Humidity:%1f\n",temperature,humidity);
	main_Page_Redraw_Inner_Temperture(temperature);
	main_Page_Redraw_Humidity(humidity); 
}

static void outdoor_Update(void)//室外温度刷屏设置
{
	static esp32_Wifi_Info_t last_weather={0};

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

typedef void (*app_job_t)(void);

static void app_Work(void *pram)
{
	app_job_t job=(app_job_t)pram;
	job();
}

static void work_Timer_cb(TimerHandle_t timers)
{
	app_job_t job=(app_job_t)pvTimerGetTimerID(timers);
	workqueue_Run(app_Work,job);
}

static void app_Timer_cb(TimerHandle_t timers)//时间中间那个点
{
	app_job_t job=(app_job_t)pvTimerGetTimerID(timers);
	job();
}
void app_Init(void)
{
	//定时去触发事件（定时器）要先创建个定时器任务，然后再创建对应定时器的句柄，之后句柄和定时器任务连接，最后启动，才算完成	
	TIMER_Time_Update=xTimerCreate("time Sync",pdMS_TO_TICKS(time_update_interval),pdTRUE,time_Update,app_Timer_cb);//等待它被触发主动执行
	TIMER_Time_Sync=xTimerCreate("time Update",pdMS_TO_TICKS(200),pdTRUE,time_Sync,work_Timer_cb);//周期任务，往下都是
	TIMER_Wifi_Update=xTimerCreate("wifi Update",pdMS_TO_TICKS(wifi_update_interval),pdTRUE,wifi_Update,work_Timer_cb);
	TIMER_Inner_Update=xTimerCreate("inner Update",pdMS_TO_TICKS(inner_update_interval),pdTRUE,inner_Update,work_Timer_cb);
	TIMER_Outdoor_Update=xTimerCreate("outdoor Update",pdMS_TO_TICKS(outdoor_update_interval),pdTRUE,outdoor_Update,work_Timer_cb);
	
	//手动执行一次
	workqueue_Run(app_Work,time_Sync);
	workqueue_Run(app_Work,wifi_Update);
	workqueue_Run(app_Work,inner_Update);
	workqueue_Run(app_Work,outdoor_Update);
	
	
	//启动
	xTimerStart(TIMER_Time_Update,0);
	xTimerStart(TIMER_Time_Sync,0);
	xTimerStart(TIMER_Wifi_Update,0);
	xTimerStart(TIMER_Inner_Update,0);
	xTimerStart(TIMER_Outdoor_Update,0);
	
} 


