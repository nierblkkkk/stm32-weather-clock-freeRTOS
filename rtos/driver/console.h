#ifndef __CONSOLE_H_
#define __CONSOLE_H_
#include "stm32f4xx.h"
#include "stdint.h"
#include "string.h"
typedef void (*console_received_func_t)(uint8_t data);
void console_Init(void);
void console_Received_Register(console_received_func_t func);
void console_W(const char str[]);
#endif
