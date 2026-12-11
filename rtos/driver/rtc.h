#ifndef __RTC_H
#define __RTC_H
#include "stm32f4xx.h"
#include "stdint.h"
#include "string.h"
#include "stdbool.h" 
#include "stdio.h"

typedef struct
{
	uint16_t year;
	uint8_t month;
	uint8_t day;
	uint8_t hour;
	uint8_t minute;
	uint8_t second;
	uint8_t weekday;
}rtc_Time_t;

void rtc_Init(void);
void rtc_Get_OnceTime(rtc_Time_t *data_time);
void rtc_Get_Time(rtc_Time_t *data_time);
void rtc_SetTime(const rtc_Time_t *data_time);
void rtc_Set_OnceTime(const rtc_Time_t *data_time);

#endif
