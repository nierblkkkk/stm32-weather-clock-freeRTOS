#include "workqueue.h"
#include "FreeRtos.h"
#include "Task.h"
#include "semphr.h"
#include "stdint.h"
#include "queue.h"//队列头文件
#include "stdio.h"
#include "string.h"

typedef struct 
{
	work_t work;
	void*parm;
}work_Message_t;

static QueueHandle_t work_queue;

static void workqueue_Func(void *pram)
{
	work_Message_t work_msg;
	while(1)
	{
		xQueueReceive(work_queue,&work_msg,portMAX_DELAY);
		//接收完后
		work_msg.work(work_msg.parm);
	
	}
}

void workqueue_Init(void)
{
	work_queue=xQueueCreate(16,sizeof(work_Message_t));
	configASSERT(work_queue);
	xTaskCreate(workqueue_Func,"Workqueue func",1024,NULL,5,NULL);
}
void workqueue_Run(work_t work,void *pram)
{
	configASSERT(work_queue);
	work_Message_t work_msg={work,pram};
	xQueueSend(work_queue,&work_msg,portMAX_DELAY);
}

