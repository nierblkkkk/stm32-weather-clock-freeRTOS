#include <stdint.h>
#include <string.h>
#include "stm32f4xx.h"
#include "timer_tick.h"

static volatile uint64_t timer_Tick_Count;
static tim_periodic_callback_t periodic_Callback;
void timer_Delay_Init(void)
{
		RCC_ClocksTypeDef RCC_ClocksStruct;	
		RCC_GetClocksFreq(&RCC_ClocksStruct);
	
//定时器时钟是外设时钟的两倍
		uint32_t APBTIM_Freq_Mhz=RCC_ClocksStruct.PCLK1_Frequency/1000/1000*2;
	
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
		TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);		
    TIM_TimeBaseStructure.TIM_Prescaler         = APBTIM_Freq_Mhz-1;
    TIM_TimeBaseStructure.TIM_CounterMode       = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period            = 999;
    TIM_TimeBaseStructure.TIM_ClockDivision     = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);    
    TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);
	  TIM_Cmd(TIM6, ENABLE);
	
		NVIC_InitTypeDef        NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel                   = TIM6_DAC_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 10;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

uint64_t Timer_Now(void)
{
    uint64_t now, last_count;
    do {
        last_count = timer_Tick_Count;
        now = timer_Tick_Count + TIM_GetCounter(TIM6);
    } while (last_count != timer_Tick_Count);

    return now;
}

uint64_t Timer_Get_Us(void)
{
    return Timer_Now();
}

uint64_t Timer_Get_Ms(void)
{
    return Timer_Now() / 1000;
}

void timer_Delay_Us(uint32_t us)
{
    uint64_t start = Timer_Now();
    while (Timer_Now() - start < (uint64_t)us);
}

void timer_Delay_Ms(uint32_t ms)
{
    uint64_t start = Timer_Now();
    while (Timer_Now() - start < (uint64_t)ms*1000);
}

void TIM6_DAC_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET) 
			{
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
        timer_Tick_Count += 1000;
				if(periodic_Callback)
					periodic_Callback ();
    }
}
