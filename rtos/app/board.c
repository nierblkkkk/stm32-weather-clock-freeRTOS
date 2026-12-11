#include "stm32f4xx.h"
#include "stdio.h"
#include "stdint.h"
#include "console.h"
#include "board.h"
#include "rtc.h"
#include "aht20.h"
#include "FreeRtos.h"
#include "Task.h"
#include "timer_tick.h"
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
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);
	
	//公式开启RTC时钟树
	PWR_BackupAccessCmd(ENABLE);//pwr使能(相当于stm32后备内部电池，当主板掉电，由PWR为RTC模块和RTC寄存器供电)
	RCC_LSEConfig(RCC_LSE_ON);//开启外部低速度32.768kHz晶振
	while(RCC_GetFlagStatus(RCC_FLAG_LSERDY)==RESET);//等待晶振稳定
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);//选择LSE为RTC时钟源
//RCC_RTCCLKCmd(ENABLE);
}

void board_Init(void)
{		
	timer_Delay_Init();
	console_Init();//串口初始化（打印日志）
	printf("[SYS]Build Data: %s %s\n",__DATE__,__TIME__);
	rtc_Init();//rtc本地时钟源
	aht20_Init();//温湿度传感器初始化
	} 

int fputc(int ch, FILE *f)
{
	USART_ClearFlag(USART1, USART_FLAG_TC);
	USART_SendData(USART1, (uint16_t)ch);
	while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
	return ch;
}
void vAssertCalled(const char *File,int line)//configASSERT的条件为假，即触发（FreeRTOSConfig.h:74-75）
{
	printf("Assert Called Failed %s(%d)\n",File,line);
	portDISABLE_INTERRUPTS();
}

void vApplicationStackOverflowHook(TaskHandle_t xTask,char *pcTaskName)//每次任务切换时都会检查栈；溢出后调用这个函数,开启位置 FreeRTOSConfig.h:47
{
		printf("Stack Over flowHook Failed %s\n",pcTaskName);
		configASSERT(0);
}

void vApplicationMallocFailedHook(void)//heap_4.c:260-261
{
		printf("Mall Failed \n");
		configASSERT(0);
}
