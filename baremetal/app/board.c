#include "stm32f4xx.h"
#include "stdio.h"
#include "stdint.h"
#include "console.h"
#include "delay.h"
#include "st7789.h"
#include "board.h"
#include "rtc.h"
#include "aht20.h"
void board_Lowlevel_Init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2,ENABLE);//屏幕使能
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C2,ENABLE);//AHT20温湿度传感器使能
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR,ENABLE);
	
	//公式开启RTC时钟树
	PWR_BackupAccessCmd(ENABLE);//pwr使能(相当于stm32后备内部电池，当主板掉电，由PWR为RTC模块和RTC寄存器供电)
	RCC_LSEConfig(RCC_LSE_ON);//开启外部低速度32.768kHz晶振
	while(RCC_GetFlagStatus(RCC_FLAG_LSERDY)==RESET);//等待晶振稳定
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);//选择LSE为RTC时钟源
//RCC_RTCCLKCmd(ENABLE);
}

void board_Init(void)
{		
	delay_TickInit();//内部cpu时间（延时封装）
	console_Init();//串口初始化（打印日志）
	printf("[SYS]Build Data: %s %s\n",__DATE__,__TIME__);
	rtc_Init();//rtc本地时钟源
	aht20_Init();//温湿度传感器初始化
	st7789_Init();//st7789屏幕初始化
	} 

int fputc(int ch, FILE *f)
{
	USART_ClearFlag(USART1, USART_FLAG_TC);
	USART_SendData(USART1, (uint16_t)ch);
	while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
	return ch;
}
