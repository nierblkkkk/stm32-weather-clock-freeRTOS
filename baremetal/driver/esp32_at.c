#include "stm32f4xx.h"
#include "stdint.h"
#include "string.h"
#include "esp32_at.h"
#include "stdbool.h"
#include "delay.h"
#include "stdio.h"


//天气时钟api链接接口 \
https://api.seniverse.com/v3/weather/now.json?key=SwhJsjVyjhqqWnmw4&location=WKQRV6P6WM81&language=en&unit=c

#define ESP32_DEBUG 	1
#define ARRAY_SIZE(arr)	(sizeof(arr)/sizeof((arr)[0]))
typedef enum
{
	AT_ACK_NONE,
	AT_ACK_OK,
	AT_ACK_ERROR,
	AT_ACK_BUSY,
	AT_ACK_READY,
}at_ack_t;

typedef struct
{
	at_ack_t ack;
	const char*string;
}	at_ack_match_t;

static const at_ack_match_t ack_Matches[]=
{
	{AT_ACK_OK,"OK\r\n"},
	{AT_ACK_ERROR,"ERROR\r\n"},
	{AT_ACK_BUSY,"busy p...\r\n"},
	{AT_ACK_READY,"ready\r\n"}
};

static char rxbuf[1024];//缓存

static void esp32_UsartWC(const char *data);

static bool esp32_Wait_Boot(uint32_t timeout);

static void esp32_Usart_Init(void)
{
	USART_InitTypeDef USART_InitStruct;
	USART_StructInit(&USART_InitStruct);
	USART_InitStruct.USART_BaudRate =115200u;
	USART_InitStruct.USART_HardwareFlowControl=USART_HardwareFlowControl_None;
	USART_InitStruct.USART_Mode=USART_Mode_Rx |USART_Mode_Tx ;
	USART_InitStruct.USART_Parity=USART_Parity_No;
	USART_InitStruct.USART_StopBits=USART_StopBits_1 ;
	USART_InitStruct.USART_WordLength =USART_WordLength_8b ;
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource2,GPIO_AF_USART2);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource3,GPIO_AF_USART2);
	
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_StructInit(&GPIO_InitStruct);
	GPIO_InitStruct.GPIO_Mode =GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_Pin =GPIO_Pin_2 |GPIO_Pin_3;
	GPIO_InitStruct.GPIO_Speed =GPIO_Speed_100MHz ;	
	GPIO_Init(GPIOA,&GPIO_InitStruct);
		
	USART_Init(USART2,&USART_InitStruct);	
	USART_Cmd(USART2,ENABLE);
} 

bool esp32_At_Init(void)
{
	esp32_Usart_Init();
	
	if(!esp32_Wait_Boot(5000))
	return false;	
	
	if(!esp32_At_Wc("AT+RESTORE",2000))//判断是否恢复出厂设置，等待ready
	return false;	
		
	if(!esp32_WaitReady(5000))
	return false;
	
	return true;
}


static void esp32_UsartWC(const char *data)
{
	while(data && *data)
	{
		while(USART_GetFlagStatus(USART2,USART_FLAG_TXE)==RESET);
		USART_SendData(USART2,*data++);
	}
	while(USART_GetFlagStatus(USART2,USART_FLAG_TXE)==RESET);
	USART_SendData(USART2,'\r');
	while(USART_GetFlagStatus(USART2,USART_FLAG_TXE)==RESET);
	USART_SendData(USART2,'\n');
}

static at_ack_t match_Internal_Ack(const char *str)
{
	for(uint32_t i=0;i<ARRAY_SIZE(ack_Matches);i++)
	{
		if(strcmp(str,ack_Matches[i].string)==0)
			return ack_Matches[i].ack;  
	}
	return AT_ACK_NONE;
}

static at_ack_t esp32_WaitReceive(uint32_t timeout)
{
		uint32_t rxlen=0;
		const char *line=rxbuf;
		uint64_t start =delay_GetMs();
	
		rxbuf[0]='\0';
	
	while(rxlen <sizeof(rxbuf)-1)
	{
			while(USART_GetFlagStatus(USART2,USART_FLAG_RXNE)==RESET)
			{
				if(delay_GetMs()-start>=timeout)
					return AT_ACK_NONE;
			}				
			rxbuf[rxlen++]=USART_ReceiveData(USART2);
			rxbuf[rxlen]='\0';
			if(rxbuf[rxlen-1]=='\n') //收到一个换行符
			{
				at_ack_t ack=match_Internal_Ack(line);
				if(ack !=AT_ACK_NONE)
				return ack;					
			line=rxlen+rxbuf;
			}
	}
	
		return AT_ACK_NONE;
}

//等待特殊信号：比如ready
bool esp32_WaitReady(uint32_t timeout)
{
	return esp32_WaitReceive(timeout)==AT_ACK_READY;		
}

bool esp32_At_Wc(const char *command,uint32_t timeout)
{
#if ESP32_DEBUG
	printf("[DEBUG]Send:%s\n",command);
#endif
	esp32_UsartWC(command);
	at_ack_t ack= esp32_WaitReceive(timeout); 
#if ESP32_DEBUG
	printf("[DEBUG]Response:\r%s\n",rxbuf);
#endif
		return ack == AT_ACK_OK;
}

const char *esp32_GetResponse(void)
{
	return rxbuf;
}

//设置Wi-Fi模式为 station
bool esp32_WifiInit(void)//设置 ESP32 为 station 模式，意思是“我要作为终端连热点”
{
	return esp32_At_Wc("AT+CWMODE=1",2000);	//wifi模式1为station,作用是启动自动连接ap的功能	\
																						前提是AP的配置保存到flash，则esp32会自动连接
}	

//为了防止esp32没有等esp32初始化完就发送AT命令而报wireless init failed报错，我们需要加这个函数
static bool esp32_Wait_Boot(uint32_t timeout)
{
	for(int i=0;i<timeout;i+=100)
	{
		if(esp32_At_Wc("AT",100))
		{
			return true;
		}				
	}
	return false;
}



//连接WIFI
bool esp32_WifiConnect(const char *ssid,const char *pwd,const char *mac)
{
	char cmd[128];	
	
	if(ssid ==NULL ||pwd==NULL)
		return false;
	
	int len=snprintf(cmd,sizeof(cmd),"AT+CWJAP=\"%s\",\"%s\"",ssid,pwd);//ssid是热点或网络名称，pwd是密码
	
	if(mac)
		snprintf(cmd+len,sizeof(cmd)-len,",\"%s\"",mac);
	
	return esp32_At_Wc(cmd,15000);
}
//解析：
static bool parse_Cwstate_Response(const char *response, esp32_Wifi_Info_t *info)
{
//			AT+CWSTATE?
//			+CWSTATE:2,"nierblk"

//			OK
	response = strstr(response, "+CWSTATE:");
	if (response == NULL)
		return false;
	
	int wifi_state;
	if (sscanf(response, "+CWSTATE:%d,\"%63[^\"]", &wifi_state, info->ssid) != 2)
		return false;
	
	info->connected = (wifi_state == 2);
	
	return true;
}
//解析：
static bool parse_Cwjap_Response(const char *response, esp32_Wifi_Info_t *info)
{
//AT+CWJAP?
//+CWJAP:"nierblk","b2:8d:bc:2e:03:cc",6,-23,0,1,3,0,1
//OK
	response = strstr(response, "+CWJAP:");
	if (response == NULL)
		return false;
	
	if (sscanf(response, "+CWJAP:\"%63[^\"]\",\"%17[^\"]\",%d,%d", info->ssid, info->bssid, &info->channel, &info->rssi) != 4)
		return false;
	
	return true;
}
//查询wifi信息和状态
bool esp32_Wifi_Info(esp32_Wifi_Info_t *info)
{
	if (!esp32_At_Wc("AT+CWSTATE?", 2000))
        return false;

    if (!parse_Cwstate_Response(esp32_GetResponse(), info))
        return false;
 if(info->connected==true)
 {	 
    if (!esp32_At_Wc("AT+CWJAP?", 2000))//WIFI状态为state，查询它的命令是AT+CWJAP?
        return false;
    
    if (!parse_Cwjap_Response(esp32_GetResponse(), info))
        return false;
 } 
    return true;
}


bool esp32_IsConnected(void)//判断是否连接
{
	esp32_Wifi_Info_t info;
	if(esp32_Wifi_Info(&info))
	{	
		return info.connected;
	}
	return false;
}

const char*esp32_GetHttp(const char *url)//网络链接请求
{
	char*txbuf=rxbuf;
	snprintf(txbuf,sizeof(rxbuf),	"AT+HTTPCLIENT=2,1,\"%s\",,,2",url);
	bool ret	= esp32_At_Wc(txbuf,5000);
	return ret ?esp32_GetResponse():NULL;
}

//月份编码
static uint8_t month_str_to_num(const char *month_str)
{
	const char *months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", 
		"Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
	for (uint8_t i = 0; i < 12; i++)
	{
		if (strcmp(month_str, months[i]) == 0)
		{
			return i + 1;
		}
	}
	return 0;
}

//星期编码
static uint8_t weekday_str_to_num(const char *weekday_str)
{
	const char *weekdays[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
	for (uint8_t i = 0; i < 7; i++) {
		if (strcmp(weekday_str, weekdays[i]) == 0)
		{
			return i + 1;
		}
	}
	return 0;
}

//时间编码
static bool parse_cipsntptime_response(const char *response, esp32_Time_t *date)
{
//	AT+CIPSNTPTIME?
//	+CIPSNTPTIME:Sun Jul 27 14:07:19 2025
//	OK
	char weekday_str[8];//存放sunday等日期
	char month_str[4];
	response = strstr(response, "+CIPSNTPTIME:");
	if (sscanf(response, "+CIPSNTPTIME:%3s %3s %hhu %hhu:%hhu:%hhu %hu", 
			   weekday_str, month_str, 
			   &date->day, &date->hour, &date->minute, &date->second, &date->year) != 7)
		return false;
	
	date->weekday = weekday_str_to_num(weekday_str);
	date->month = month_str_to_num(month_str);
	
	return true;
}





//获取SNTP程序（3个，初始化，解析时间，获取SNTP时间）
bool esp32_InitSntp(void)//从网络对时服务器中拿时间
{
	if(!esp32_At_Wc("AT+CIPSNTPCFG=1,8",2000)) //1,8是要发送的地区号码，需要自己改
			return false;
	
	return true;
}

bool esp32_GetTime(esp32_Time_t *date)
{
	if(!esp32_At_Wc("AT+CIPSNTPTIME?",2000))//取网络时间,
			return false;
	
	if (!parse_cipsntptime_response(esp32_GetResponse(), date))
        return false;
	
	return true;
}

bool esp32_GetSntpTime(esp32_Time_t *date)//取新知天气数据
{
    if (!esp32_At_Wc("AT+CIPSNTPTIME?", 2000))
        return false;
    
    if (!parse_cipsntptime_response(esp32_GetResponse(), date))
        return false;
    
    return true;
}



