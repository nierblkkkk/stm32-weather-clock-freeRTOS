#ifndef __AHT20_H_
#define __AHT20_H_
#include "stdbool.h"
#include "stdint.h"

bool aht20_Init(void);	
static bool aht20_write(uint8_t data[],uint32_t length);
static bool aht20_read(uint8_t data[],uint32_t length);
static bool aht20_read_status(uint8_t *status);
bool aht20_start_measurement(void);
bool aht20_wait_measurement(void);
bool aht20_read_measurement(float *temperature,float *humidity);
void i2c_test_start(void);
#endif
