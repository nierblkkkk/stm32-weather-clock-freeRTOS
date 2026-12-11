#include "stdbool.h"
#include "stdint.h"
#include "stm32f4xx.h"
#include "timer_tick.h"
#include "stdio.h"
#include "aht20.h"
#include "FreeRtos.h"
#include "Task.h"
static bool aht20_write(uint8_t data[],uint32_t length);
static bool aht20_read(uint8_t data[],uint32_t length);
static bool aht20_is_ready(void);

bool aht20_Init(void)//写完
{
	I2C_InitTypeDef I2C_InitStruct;
	I2C_StructInit(&I2C_InitStruct);
	I2C_InitStruct.I2C_Ack =I2C_Ack_Enable;
	I2C_InitStruct.I2C_AcknowledgedAddress =I2C_AcknowledgedAddress_7bit;
	I2C_InitStruct.I2C_ClockSpeed=100ul*1000ul;
	I2C_InitStruct.I2C_DutyCycle =I2C_DutyCycle_2;
	I2C_InitStruct.I2C_Mode =I2C_Mode_I2C;
	I2C_InitStruct.I2C_OwnAddress1 =0x00;
	I2C_Init(I2C1,&I2C_InitStruct);
	I2C_Cmd(I2C1,ENABLE); // I2C_Init只配置参数不会使能外设，缺少I2C_Cmd会导致I2C1未启动，发送指令超时返回false
	
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_StructInit(&GPIO_InitStruct);
	GPIO_InitStruct.GPIO_Mode =GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_OType =GPIO_OType_OD;
	GPIO_InitStruct.GPIO_PuPd =GPIO_PuPd_NOPULL;
	GPIO_InitStruct.GPIO_Speed =GPIO_High_Speed;
  GPIO_InitStruct.GPIO_Pin =GPIO_Pin_6|GPIO_Pin_7;
  GPIO_Init(GPIOB,&GPIO_InitStruct);
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource6,GPIO_AF_I2C1);
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource7,GPIO_AF_I2C1);
	vTaskDelay(pdMS_TO_TICKS(40));
	if(aht20_is_ready())
		return true;
	
	if(!aht20_write((uint8_t[]){0xBE,0X08,0x00},3))//写操作前主机需要向从机发送0xBE,0X08,0x00（要求就是这样）
		return false;
	
	for(uint32_t t=0;t<20;t++)
	{
		vTaskDelay(pdMS_TO_TICKS(5));
		if(aht20_is_ready())
			return true;
	}
	return false;
}
#define I2C_CHECK_EVENT(EVENT,TIMEOUT,NAME) \
	do{ \
			uint32_t timeout=TIMEOUT; \
			while(!I2C_CheckEvent(I2C1,EVENT)&&timeout>0) { \
				timer_Delay_Ms(10); \
				timeout-=10;  \
				}	\
			if(timeout<=0){ \
					printf("[AHT20]%s, SR1=0x%x",NAME,(unsigned int)I2C1->SR1); \
					printf(" SR2=0x%x fail\\n",(unsigned int)I2C1->SR2); \
					return false; \
				} \
		}while(0)
		
static bool aht20_write(uint8_t data[],uint32_t length)//写完
{
	I2C_AcknowledgeConfig(I2C1,ENABLE); //原代码I2C2用不了，换成I2C1
	I2C_GenerateSTART(I2C1,ENABLE);
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_MODE_SELECT,1000,"[AHT20]Write_START\n"); //等START完成（SB置位）再发从机地址，避免START未完成就写DR导致超时
	I2C_Send7bitAddress(I2C1,0x70,I2C_Direction_Transmitter); //stdlib writes the bus byte directly, AHT20 write = 0x70
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED,1000,"[AHT20]Write_ADDR\n");//判断AHT20从机是否存在，打印就是不存在
	for(uint32_t i=0;i<length;i++)
	{
		I2C_SendData(I2C1,data[i]);
		if(i==length-1)
			I2C_CHECK_EVENT(I2C_EVENT_MASTER_BYTE_TRANSMITTED,1000,"[AHT20]Write_LASTBYTE\n"); //最后一个字节要等待BTF/TXE到齐，确保数据发完再发STOP
		else
			I2C_CHECK_EVENT(I2C_EVENT_MASTER_BYTE_TRANSMITTING,1000,"[AHT20]Write_BYTE\n");
	}
	I2C_GenerateSTOP(I2C1,ENABLE);
	return true;
}	
	
static bool aht20_read(uint8_t data[],uint32_t length)
{
	I2C_AcknowledgeConfig(I2C1,ENABLE); 
	I2C_GenerateSTART(I2C1,ENABLE);
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_MODE_SELECT,1000,"[AHT20]Read_START\n");
	I2C_Send7bitAddress(I2C1,0x71,I2C_Direction_Receiver); //AHT20 read = 0x71
	I2C_CHECK_EVENT(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED,1000,"[AHT20]Read_ADDR\n");
	for(uint32_t i=0;i<length;i++)
	{
		if(i==length-1)
		{
			I2C_AcknowledgeConfig(I2C1,DISABLE); //读完倒数第二字节后关ACK，让从机在最后一字节后释放SDA
		}
		I2C_CHECK_EVENT(I2C_EVENT_MASTER_BYTE_RECEIVED,1000,"[AHT20]Read_BYTE\n");
		data[i]=I2C_ReceiveData(I2C1); 
	}
	I2C_GenerateSTOP(I2C1,ENABLE); 
	return true;
}

static bool aht20_read_status(uint8_t *status)
{

	uint8_t cmd=0x71;
	if(!aht20_write(&cmd,1))
			return false;
	if(!aht20_read(status,1))
		return false;
	
	return true;
}

static bool aht20_is_busy(void)//
{
	uint8_t status;
	if(!aht20_read_status(&status))
			return false;
	return (status & 0x80)!=0;
}

static bool aht20_is_ready(void)//
{
	uint8_t status;
	if(!aht20_read_status(&status))
			return false;
	return (status & 0x08)!=0;
}

bool aht20_start_measurement(void)//读温度时，主机除了要发送0x70之外，还要发送0xAC、0x33、0x00，触发测量
{
	return aht20_write((uint8_t[]){0xAC,0x33,0x00},3); 
}

bool aht20_wait_measurement(void)
{
	/* codex说：AHT20触发测量后需要等约80ms，这里通过读取状态寄存器bit7判断忙状态。
	 * 最多等待100次x2ms，超时返回false，避免一直死等。 */
	for(uint32_t t=0; t<20; t++)
	{
		vTaskDelay(pdMS_TO_TICKS(10));
		if(!aht20_is_busy())
		{
			timer_Delay_Ms(2);
			
		}
		return true;
	}
	return false;
}

bool aht20_read_measurement(float *temperature,float *humidity)//没写完
{
	/* 原函数无入参且空实现，无法输出温度/湿度，这里改为带指针出参。
	 * 读取流程：发送0x71命令，读取6字节数据。
	 * 湿度20bit：raw[1]<<12 | raw[2]<<4 | raw[3]>>4
	 * 温度20bit：(raw[3]&0x0F)<<16 | raw[4]<<8 | raw[5]
	 * 换算公式：
	 *   RH = rawHum / (1<<20) * 100
	 *   T  = rawTemp / (1<<20) * 200 - 50
	 */
	uint8_t cmd=0x71;
	uint8_t raw[6]={0};
	uint32_t raw_hum=0;
	uint32_t raw_temp=0;

	if(temperature==NULL || humidity==NULL)
		return false;

	if(!aht20_write(&cmd,1))
		return false;

	if(!aht20_read(raw,sizeof(raw)))
		return false;

	/* 状态字节bit7为1表示测量中，此时数据无效 */
	if(raw[0] & 0x80)
		return false;

	raw_hum = ((uint32_t)raw[1]<<12) | ((uint32_t)raw[2]<<4) | ((uint32_t)raw[3]>>4);
	raw_temp= ((uint32_t)(raw[3]&0x0F)<<16) | ((uint32_t)raw[4]<<8) | raw[5];

	*humidity    = (float)raw_hum / (1UL<<20) * 100.0f;
	*temperature = (float)raw_temp / (1UL<<20) * 200.0f - 50.0f;

	return true;
}

void i2c_test_start(void)//测试i2c的标志位来判断硬件或软件的问题
{
	// 配置 B6/B7 为 I2C1 AF（见上面）
	// I2C1 使能
	I2C_GenerateSTART(I2C1, ENABLE);
	uint32_t t;
	uint32_t sr1 = 0;
	for(t=0; t<100; t++)
	{
		sr1 = I2C1->SR1;
		if(sr1 & I2C_SR1_SB)
		{
			printf("I2C1 SB set\r\n");
			break;
		}
		timer_Delay_Ms(1);
	}
	printf("I2C1 SR1=0x%x SR2=0x%x\n", (unsigned)sr1, (unsigned)I2C1->SR2);
}
