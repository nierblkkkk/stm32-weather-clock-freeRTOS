#ifndef __DELAY_H_
#define __DELAY_H_
#include "stdint.h"
#include "string.h"
#include "stm32f4xx.h"

typedef void (*periodic_Callback_t)(void);
void delay_TickInit(void);
uint64_t delay_GetNow(void);
uint64_t delay_GetUs(void);
uint64_t delay_GetMs(void);
void delay_Us(uint32_t us);
void delay_Ms(uint32_t ms);
void delay_Register_Periodic_Callback(periodic_Callback_t callback);

#endif
