#ifndef __ESP32_AT_H_
#define __ESP32_AT_H_
#include "stm32f4xx.h"
#include "stdint.h"
#include "string.h"
#include "stdbool.h"
#include "delay.h"
#include "stdio.h"

typedef struct 
{
	bool connected;
	char ssid[64];
	char bssid[18];
	int rssi;
	char mac;
	int channel;
}	esp32_Wifi_Info_t;

typedef struct
{
	uint16_t year;
	uint8_t month;
	uint8_t day;
	uint8_t hour;
	uint8_t minute;
	uint8_t second;
	uint8_t weekday;
}esp32_Time_t;

bool esp32_At_Init(void);
bool esp32_WaitReady(uint32_t timeout); 
bool esp32_At_Wc(const char *command,uint32_t timeout);
bool esp32_WifiInit(void);
bool esp32_Wifi_Info(esp32_Wifi_Info_t *info);
bool esp32_WifiConnect(const char *ssid,const char *pwd,const char *mac);
bool esp32_IsConnected(void);
const char *esp32_GetResponse(void);
bool esp32_GetSntpTime(esp32_Time_t *date);
bool esp32_InitSntp(void);
const char*esp32_GetHttp(const char *url);

#endif
