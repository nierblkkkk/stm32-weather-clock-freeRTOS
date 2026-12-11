#include "stm32f4xx.h"
#include "stdint.h"
#include "string.h"
#include "esp32_at.h"
#include "stdbool.h"
#include "FreeRtos.h"
#include "Task.h"
#include "stdio.h"
#include "semphr.h"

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
static char *rxline;
static char rxbuf[1024];//缓存
static  uint32_t  rxlen;
static  at_ack_t rxack;
static SemaphoreHandle_t esp32_Ack_Semapho;//创建信号量

static bool esp32_At_Wc(const char *command,uint32_t timeout);
static bool esp32_Wait_Boot(uint32_t timeout);
static bool esp32_WaitReady(uint32_t timeout);


static void esp32_IO_Init(void)
{
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource2,GPIO_AF_USART2);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource3,GPIO_AF_USART2);	
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_StructInit(&GPIO_InitStruct);
	GPIO_InitStruct.GPIO_Mode =GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_Pin =GPIO_Pin_2 |GPIO_Pin_3;
	GPIO_InitStruct.GPIO_Speed =GPIO_Speed_100MHz ;	
	GPIO_Init(GPIOA,&GPIO_InitStruct);
}
static void esp32_DMA_Init(void)
{
	DMA_InitTypeDef DMA_InitStruct;
	DMA_StructInit(&DMA_InitStruct);
	DMA_InitStruct.DMA_Channel=DMA_Channel_4;
	DMA_InitStruct.DMA_PeripheralBaseAddr=(uint32_t)&USART1->DR;
	DMA_InitStruct.DMA_DIR=DMA_DIR_MemoryToPeripheral;
	DMA_InitStruct.DMA_PeripheralInc=DMA_PeripheralInc_Disable;
	DMA_InitStruct.DMA_MemoryInc=DMA_MemoryInc_Enable;
	DMA_InitStruct.DMA_PeripheralDataSize=DMA_PeripheralDataSize_Byte;
	DMA_InitStruct.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;
	DMA_InitStruct.DMA_Mode=DMA_Mode_Normal;
	DMA_InitStruct.DMA_Priority=DMA_Priority_Medium;
	DMA_InitStruct.DMA_FIFOMode=DMA_FIFOMode_Enable;
	DMA_InitStruct.DMA_FIFOThreshold=DMA_FIFOThreshold_Full;
	DMA_InitStruct.DMA_MemoryBurst=DMA_MemoryBurst_INC8;
	DMA_InitStruct.DMA_PeripheralBurst=DMA_PeripheralBurst_Single;
	DMA_Init(DMA1_Stream6,&DMA_InitStruct);
}
static void esp32_INT_Init(void)
{
	NVIC_InitTypeDef  NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel =USART2_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority =5;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority =0;
	NVIC_InitStruct.NVIC_IRQChannelCmd =ENABLE;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_SetPriority(USART2_IRQn,5);
}
static void esp32_USART_Init(void)
{
	USART_InitTypeDef USART_InitStruct;
	USART_StructInit(&USART_InitStruct);
	USART_InitStruct.USART_BaudRate =115200u;
	USART_InitStruct.USART_HardwareFlowControl=USART_HardwareFlowControl_None;
	USART_InitStruct.USART_Mode=USART_Mode_Rx |USART_Mode_Tx ;
	USART_InitStruct.USART_Parity=USART_Parity_No;
	USART_InitStruct.USART_StopBits=USART_StopBits_1 ;
	USART_InitStruct.USART_WordLength =USART_WordLength_8b ;
	USART_Init(USART2,&USART_InitStruct);	
	USART_DMACmd(USART2,USART_DMAReq_Tx,ENABLE);//发送端只需要发送AT指令（已知），所以用DMA
	USART_ITConfig(USART2,USART_IT_RXNE,ENABLE);//不知道什么时候收到什么数据，因此要用中断
	USART_Cmd(USART2,ENABLE);
}

static void esp32_Init(void)
{
	
	esp32_USART_Init();
	esp32_DMA_Init();
	esp32_INT_Init();
	esp32_IO_Init();
	
} 

bool esp32_At_Init(void)
{
	esp32_Ack_Semapho=xSemaphoreCreateBinary();//二值信号量
	configASSERT(esp32_Ack_Semapho);
	
	esp32_Init();
	
	if(!esp32_Wait_Boot(5000))
	return false;	
	
	if(!esp32_At_Wc("AT+RESTORE\r\n",2000))//判断是否恢复出厂设置，等待ready
	return false;	
		
	if(!esp32_WaitReady(5000))
	return false;
	
	return true;
}

static void esp32_UsartWC(const char *data)
{
	//异步函数
	uint32_t len=strlen(data);
	DMA2_Stream6->M0AR=(uint32_t)data;	//给DMA指定数据	
	DMA2_Stream6->NDTR=len;//指定搬运长度
	DMA_ClearFlag(DMA1_Stream6,DMA_FLAG_DMEIF6);
	DMA_Cmd(DMA1_Stream6,ENABLE);//启动
	//函数返回时，事情刚开始，还没做完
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
	//同步
		rxlen=0;
		rxline=rxbuf;
		bool ack=(xSemaphoreTake(esp32_Ack_Semapho,pdMS_TO_TICKS(timeout))==pdPASS);
		return ack==1 ? rxack: AT_ACK_NONE;
	//函数返回时，事情已经做完了
}

//等待特殊信号：比如ready
static bool esp32_WaitReady(uint32_t timeout)
{
	return esp32_WaitReceive(timeout)==AT_ACK_READY;		
}

static bool esp32_At_Wc(const char *command,uint32_t timeout)
{
#if ESP32_DEBUG
	printf("[DEBUG]Send:%s\n",command);
#endif
	esp32_UsartWC(command);//异步
	at_ack_t ack= esp32_WaitReceive(timeout); //同步
#if ESP32_DEBUG
	printf("[DEBUG]Response:\r%s\n",rxbuf);
#endif
		return ack == AT_ACK_OK;
}

static const char *esp32_GetResponse(void)
{
	return rxbuf;
}

//设置Wi-Fi模式为 station
bool esp32_WifiInit(void)//设置 ESP32 为 station 模式，意思是“我要作为终端连热点”
{
	return esp32_At_Wc("AT+CWMODE=1\r\n",2000);	//wifi模式1为station,作用是启动自动连接ap的功能	\
																						前提是AP的配置保存到flash，则esp32会自动连接
}	

//为了防止esp32没有等esp32初始化完就发送AT命令而报wireless init failed报错，我们需要加这个函数
static bool esp32_Wait_Boot(uint32_t timeout)
{
	for(int i=0;i<timeout;i+=100)
	{
		if(esp32_At_Wc("AT\r\n",100))
		{
			return true;
		}				
	}
	return false;
}



//连接WIFI
bool esp32_WifiConnect(const char *ssid,const char *pwd,const char *mac)
{
	char *cmd=rxbuf;
	if(ssid ==NULL ||pwd==NULL)
		return false;
	int len=snprintf(cmd,sizeof(rxbuf),"AT+CWJAP=\"%s\",\"%s\"\r\n",ssid,pwd);//ssid是热点或网络名称，pwd是密码
	
	if(mac)
		snprintf(cmd+len,sizeof(rxbuf)-len,",\"%s\"",mac);
	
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
	if (!esp32_At_Wc("AT+CWSTATE?\r\n", 2000))
        return false;

    if (!parse_Cwstate_Response(esp32_GetResponse(), info))
        return false;
 if(info->connected==true)
 {	 
    if (!esp32_At_Wc("AT+CWJAP?\r\n", 2000))//WIFI状态为state，查询它的命令是AT+CWJAP?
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
	snprintf(txbuf,sizeof(rxbuf),	"AT+HTTPCLIENT=2,1,\"%s\",,,2\r\n",url);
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
	if(!esp32_At_Wc("AT+CIPSNTPCFG=1,8\r\n",2000)) //1,8是要发送的地区号码，需要自己改
			return false;
	
	return true;
}

bool esp32_GetTime(esp32_Time_t *date)
{
	if(!esp32_At_Wc("AT+CIPSNTPTIME?\r\n",2000))//取网络时间,
			return false;
	
	if (!parse_cipsntptime_response(esp32_GetResponse(), date))
        return false;
	
	return true;
}

bool esp32_GetSntpTime(esp32_Time_t *date)//取新知天气数据
{
    if (!esp32_At_Wc("AT+CIPSNTPTIME?\r\n", 2000))
        return false;
    
    if (!parse_cipsntptime_response(esp32_GetResponse(), date))
        return false;
    
    return true;
}

void Usart2_IRQHandler(void)
{
	
	if(USART_GetITStatus(USART2,USART_IT_RXNE)==SET)
	{
	if(rxlen <sizeof(rxbuf)-1)
	{
			rxbuf[rxlen++]=USART_ReceiveData(USART2);
			
			if(rxbuf[rxlen-1]=='\n') //收到一个换行符
			{
				rxbuf[rxlen]='\0';
				at_ack_t ack=match_Internal_Ack(rxline);
			
				if(ack !=AT_ACK_NONE)
				{
						rxack =ack;
						BaseType_t pxHigherPriorityTaskWoken=pdFALSE;
						xSemaphoreGiveFromISR(esp32_Ack_Semapho,&pxHigherPriorityTaskWoken);
						portYIELD_FROM_ISR(pxHigherPriorityTaskWoken);
				}
				rxline=rxlen+rxbuf;
			}
	}
		USART_ClearITPendingBit(USART2,USART_IT_RXNE);
	}
}

