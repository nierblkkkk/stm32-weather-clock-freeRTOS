#include "stm32f4xx.h"
#include "stdint.h"
#include "string.h"
#include "console.h"
#include "stdio.h"
#include "FreeRTOS.h"
#include "Task.h"
#include "semphr.h"
static console_received_func_t received_func;
static SemaphoreHandle_t console_W_Semapho;//创建信号量
void console_IO_Init(void)
{
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource9,GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource10,GPIO_AF_USART1);
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_StructInit(&GPIO_InitStruct);
	GPIO_InitStruct.GPIO_Mode =GPIO_Mode_AF ;
	GPIO_InitStruct.GPIO_Speed =GPIO_Speed_100MHz ;
	GPIO_InitStruct.GPIO_Pin =GPIO_Pin_9 |GPIO_Pin_10;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
}

void console_USART_Init(void)
{
	USART_InitTypeDef USART_InitStruct;
	USART_StructInit(&USART_InitStruct);
	USART_InitStruct.USART_BaudRate =115200u;
	USART_InitStruct.USART_HardwareFlowControl=USART_HardwareFlowControl_None;
	USART_InitStruct.USART_Mode=USART_Mode_Rx |USART_Mode_Tx ;
	USART_InitStruct.USART_Parity=USART_Parity_No;
	USART_InitStruct.USART_StopBits=USART_StopBits_1 ;
	USART_InitStruct.USART_WordLength =USART_WordLength_8b ;
	
	USART_Init(USART1,&USART_InitStruct);	
	USART_ITConfig(USART1,USART_IT_RXNE,ENABLE);
	USART_DMACmd(USART1,USART_DMAReq_Tx,ENABLE);
	USART_Cmd(USART1,ENABLE);
}

void console_DMA_Init(void)
{
		DMA_InitTypeDef DMA_InitStruct;
		DMA_StructInit(&DMA_InitStruct);
		DMA_InitStruct.DMA_Channel=DMA_Channel_4;
		DMA_InitStruct.DMA_PeripheralBaseAddr=(uint32_t)&USART1->DR;
		DMA_InitStruct.DMA_DIR=DMA_DIR_MemoryToPeripheral;
		DMA_InitStruct.DMA_PeripheralInc=DMA_PeripheralInc_Disable;
		DMA_InitStruct.DMA_MemoryInc=DMA_MemoryInc_Enable;
		DMA_InitStruct.DMA_PeripheralDataSize=DMA_PeripheralDataSize_Byte;
		DMA_InitStruct.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;
		DMA_InitStruct.DMA_Mode=DMA_Mode_Normal;
		DMA_InitStruct.DMA_Priority=DMA_Priority_Low;
		DMA_InitStruct.DMA_FIFOMode=DMA_FIFOMode_Enable;
		DMA_InitStruct.DMA_FIFOThreshold=DMA_FIFOThreshold_Full;
		DMA_InitStruct.DMA_MemoryBurst=DMA_MemoryBurst_INC8;
		DMA_InitStruct.DMA_PeripheralBurst=DMA_PeripheralBurst_Single;
		DMA_ITConfig(DMA2_Stream7,DMA_IT_TC,ENABLE);
		DMA_Init(DMA2_Stream7,&DMA_InitStruct);
}

void console_INT_Init(void)
{
//RX的中断配置
	NVIC_InitTypeDef  NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel =USART1_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority =5;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority =0;
	NVIC_InitStruct.NVIC_IRQChannelCmd =ENABLE;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_SetPriority(USART1_IRQn,5);//很奇怪，不懂为什么上面优先级设置失败，得手动设置
//DM2的中断配置
	NVIC_InitStruct.NVIC_IRQChannel =DMA2_Stream7_IRQn;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_SetPriority(DMA2_Stream7_IRQn,5);
}

void console_Init(void)
{
	console_W_Semapho=xSemaphoreCreateBinary();//信号量变成二值信号量
	configASSERT(console_W_Semapho);//判断创建是否成功，如果为NULL，则不会往下
	console_USART_Init();
	console_DMA_Init();
	console_INT_Init();
	console_IO_Init();
}

void console_W(const char str[])
{
	uint32_t len =strlen(str);
	do
	{
		uint32_t chunk_size=len<65535 ?len:65535;
		DMA_InitTypeDef DMA_InitStruct;
		DMA_StructInit(&DMA_InitStruct);
		
//		DMA_InitStruct.DMA_Memory0BaseAddr=(uint32_t)data;
		DMA2_Stream7->M0AR=(uint32_t)str;		
		
//		DMA_InitStruct.DMA_BufferSize =chunk_size;
		DMA2_Stream7->NDTR=chunk_size;
		
		DMA_Cmd(DMA2_Stream7,ENABLE);
//		SPI_I2S_DMACmd(SPI2,SPI_I2S_DMAReq_Tx,ENABLE);
		
//		while(DMA_GetFlagStatus(DMA2_Stream7,DMA_FLAG_TCIF7)==RESET);
//		DMA_ClearFlag(DMA2_Stream7,DMA_FLAG_TCIF7);
		xSemaphoreTake(console_W_Semapho,portMAX_DELAY);//和上面作用一样，不过不用死等，解决了CPU垃圾时间\
																																					(portMAX_DELAY是不做超时限制）
		
		str+=chunk_size;
		len-=chunk_size;		
	}while(len >0);
	while(USART_GetFlagStatus(USART1,USART_FLAG_TC)==RESET);
	USART_ClearFlag(USART1,USART_FLAG_TC);
}

void usart_Received_Register(console_received_func_t func)
{
    received_func = func;
}

void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
    {
        if (received_func != NULL)
        {
            uint8_t data = USART_ReceiveData(USART1);
            received_func(data);
        }
        
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}

void DMA2_Stream7_IRQHandler(void)
{
	if(DMA_GetITStatus(DMA2_Stream7,DMA_IT_TCIF7)==SET)
	{
		BaseType_t pxHigherPriorityTaskWoken=pdFALSE;//相当于一个回执单，它回答了这此Give是否有更高优先级任务被唤醒
		//pdFALSE默认不换人（没有优先级比我高的），pdTRUE换人（有优先级比我高的）
		xSemaphoreGiveFromISR(console_W_Semapho,&pxHigherPriorityTaskWoken);//中断通知需要信号量，第一步创建信号量，第二步将信号量变成二值信号量，第三高优先级任务创建，第四发通知\
																																					把等待的任务从阻塞至就绪（就是把睡着的人，列为醒着准备接收任务的人（cpu），但还没得到任务（cpu)，\
																																					因此需要切换上下文（得到任务）
		portYIELD_FROM_ISR(pxHigherPriorityTaskWoken);	//挂起一次pendSV异常，一异常就会上下文切换，上下文切换(WHY?)
		DMA_ClearITPendingBit(DMA2_Stream7,DMA_IT_TCIF7);
	}		
}
