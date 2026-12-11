#ifndef __PAGE_H_
#define __PAGE_H_
#include "rtc.h"
void welcome_PageDispaly(void);
void error_Page_Display(const char *mag);
void wifi_Connect_Page(void);
void main_Page(void);
void main_Page_Redraw_Ssid(const char *ssid);
void main_Page_Redraw_Inner_Temperture(float temperture);
void main_Page_Redraw_Outdoor_Temperture(float temperture);
void main_Page_Redraw_Humidity(float humidity);
void main_Page_Redraw_City(const char *city);
void main_Page_Redraw_Outdoor_Weather_Icon(const int code);
void main_Page_Redraw_Time(rtc_Time_t *time);
void main_Page_Redraw_Date(rtc_Time_t *Date);


#endif
