#include "stm32f4xx.h"
#include "stdint.h"
#include "string.h"
#include "console.h"
#include "stdio.h"

static console_received_func_t received_func;
void console_Init(void)
{
	USART_InitTypeDef USART_InitStruct;
	USART_StructInit(&USART_InitStruct);
	
	USART_InitStruct.USART_BaudRate =115200u;
	USART_InitStruct.USART_HardwareFlowControl=USART_HardwareFlowControl_None;
	USART_InitStruct.USART_Mode=USART_Mode_Rx |USART_Mode_Tx ;
	USART_InitStruct.USART_Parity=USART_Parity_No;
	USART_InitStruct.USART_StopBits=USART_StopBits_1 ;
	USART_InitStruct.USART_WordLength =USART_WordLength_8b ;
	
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource9,GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource10,GPIO_AF_USART1);
	
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_StructInit(&GPIO_InitStruct);
	GPIO_InitStruct.GPIO_Mode =GPIO_Mode_AF ;
	GPIO_InitStruct.GPIO_Speed =GPIO_Speed_100MHz ;
	GPIO_InitStruct.GPIO_Pin =GPIO_Pin_9 |GPIO_Pin_10;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
		
	USART_Init(USART1,&USART_InitStruct);	
	USART_ITConfig(USART1,USART_IT_RXNE,ENABLE);
	USART_Cmd(USART1,ENABLE);
	
	NVIC_InitTypeDef  NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel =USART1_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority =5;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority =0;
	NVIC_InitStruct.NVIC_IRQChannelCmd =ENABLE;
	NVIC_Init(&NVIC_InitStruct);
}

void console_W(const char str[])
{
	int len =strlen(str);
	for(int i=0;i<len;i++)
	{
		USART_ClearFlag(USART1,USART_IT_TC);
		USART_SendData(USART1,str[i]);
		while(USART_GetFlagStatus(USART1,USART_IT_TC)==RESET); 
	}

}

void usart_Received_Register(console_received_func_t func)
{
    received_func = func;
}

void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        if (received_func != NULL)
        {
            uint8_t data = USART_ReceiveData(USART1);
            received_func(data);
        }
        
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}


