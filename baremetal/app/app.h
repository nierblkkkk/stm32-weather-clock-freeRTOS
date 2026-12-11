#ifndef __APP_H__
#define __APP_H__
#define WIFI_VERSION 			"v1.0"
#define WIFI_SSID					"nierblk"
#define	WIFI_PASSWORD			"cnmbgw82ndjya"
void wifi_Init(void);
void wifi_WaitConnect(void);
void main_Loop_Init(void);
void main_Loop(void);
#endif
