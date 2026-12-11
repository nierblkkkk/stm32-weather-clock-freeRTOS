#ifndef __TIMER_TICK_H__
#define __TIMER_TICK_H__

#include <stdint.h>
typedef void(*tim_periodic_callback_t)(void);
void timer_Delay_Init(void);
uint64_t Timer_Now(void);
uint64_t Timer_Get_Us(void);
uint64_t Timer_Get_Ms(void);
void timer_Delay_Us(uint32_t us);
void timer_Delay_Ms(uint32_t ms);
void timer_Register_Perioic_Callback(tim_periodic_callback_t callback);
#endif /* __TIMER_TICK_H__ */
