#include "stm32f4xx.h"
#include "stdint.h"
#include "string.h"
#include "string.h"
#include "rtc.h"
#include "delay.h"

void rtc_Init(void)
{
	RTC_InitTypeDef  RTC_InitStructure;
	RTC_StructInit(&RTC_InitStructure);
	RTC_Init(&RTC_InitStructure);
	
	RCC_RTCCLKCmd(ENABLE);
	RTC_WaitForSynchro();
}

void rtc_Set_OnceTime(const rtc_Time_t *data_time)
{
	RTC_DateTypeDef	date;
	RTC_TimeTypeDef	time;
	
	RTC_DateStructInit(&date);
	RTC_TimeStructInit(&time);

	date.RTC_Year=data_time->year-2000;
	date.RTC_Month=data_time->month;
	date.RTC_Date= data_time->day; 
	date.RTC_WeekDay=data_time->weekday; 
	time.RTC_Hours=data_time->hour; 
	time.RTC_Minutes=data_time->minute; 
	time.RTC_Seconds=data_time->second;  
	
	RTC_SetDate(RTC_Format_BIN,&date);
	RTC_SetTime(RTC_Format_BIN,&time); 

}

void rtc_Get_OnceTime(rtc_Time_t *date_time)
{
	RTC_DateTypeDef	date;
	RTC_TimeTypeDef	time;
	
	RTC_DateStructInit(&date);
	RTC_TimeStructInit(&time);

	RTC_GetTime(RTC_Format_BIN,&time); 
	RTC_GetDate(RTC_Format_BIN,&date);
	
	date_time->year=2000+date.RTC_Year;
	date_time->month=date.RTC_Month;
  date_time->day=date.RTC_Date; 
	date_time->weekday=date.RTC_WeekDay; 
	date_time->hour=time.RTC_Hours; 
	date_time->minute=time.RTC_Minutes; 
	date_time->second=time.RTC_Seconds; 
}

void rtc_SetTime(const rtc_Time_t *date_time)
{
	rtc_Time_t rtime;
	do{
	rtc_Set_OnceTime(date_time);//读时间有问题
	rtc_Get_OnceTime(&rtime);	//这个会有动作存进来，所以不是它的问题
	}while(date_time->second!=rtime.second);
} 

void rtc_Get_Time(rtc_Time_t *date_time)
{
	rtc_Time_t time1;
	rtc_Time_t time2;
	do
	{
	rtc_Get_OnceTime(&time1);
	rtc_Get_OnceTime(&time2);
	}while(memcmp(&time1,&time2,sizeof(rtc_Time_t))!=0);

	memcpy(date_time,&time1,sizeof(rtc_Time_t)); 
}
