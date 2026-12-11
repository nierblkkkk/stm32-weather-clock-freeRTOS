#include "stdint.h"
#include "string.h"
#include "stm32f4xx.h"
#include "delay.h"
//一：SystemCoreClock默认是168M脉冲，也就是1秒有168M脉冲，那168000个脉冲，是多少时间？168000/168000000=0.001s，为1ms
#define TICK_MS (SystemCoreClock /1000)//使用系统内核时钟频率MS,168MHZ
#define TICK_US (SystemCoreClock /1000000)//使用系统内部时钟US

static volatile uint64_t systick_Count;
static periodic_Callback_t Periodic_Callback;

void delay_TickInit(void)//SysTick初始化，cpu自带的计数器
{
	SysTick->LOAD=TICK_MS;//1MS的倒计时，看“一”解释
	SysTick ->VAL =0;
	SysTick->CTRL=SysTick_CTRL_CLKSOURCE_Msk |SysTick_CTRL_TICKINT_Msk|SysTick_CTRL_ENABLE_Msk;
}

uint64_t delay_GetNow(void)
{
	uint64_t Now,last_Count;
	do
	{
		last_Count =systick_Count;
	  Now= systick_Count+(SysTick->LOAD-SysTick ->VAL);
	}
	while(last_Count!=systick_Count);
	return Now;
	}
	

uint64_t delay_GetUs(void)
{
return delay_GetNow()/TICK_US;
}

uint64_t delay_GetMs(void)
{
return delay_GetNow()/TICK_MS;
}

void delay_Us(uint32_t us)
{
	uint64_t Now=delay_GetNow();
	while(delay_GetNow()-Now<(uint64_t)us*TICK_US);
}

void delay_Ms(uint32_t ms)
{
	uint64_t Now=delay_GetNow();
	while(delay_GetNow()-Now<(uint64_t)ms*TICK_MS);
}

void delay_Register_Periodic_Callback(periodic_Callback_t callback)
{
	Periodic_Callback= callback; 
}	

void SysTick_Handler(void)//定义回调函数||函数名不正确会导致进不了累加函数，进而跳进启动文件里的默认死循环，整个程序卡死
{
	systick_Count +=TICK_MS;
	if(Periodic_Callback)
		Periodic_Callback();
}
