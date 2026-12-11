#ifndef __WORKQUEUE_H_
#define __WORKQUEUE_H_
#include "stdint.h"
#include "stdio.h"
#include "string.h"
typedef void (*work_t)(void *pram);
void workqueue_Init(void);
void workqueue_Run(work_t work,void *pram);
#endif
