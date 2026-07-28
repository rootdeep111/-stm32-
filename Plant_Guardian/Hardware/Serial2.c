#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include <stdarg.h>
#include "FreeRTOS.h"
#include "task.h"

char Serial_RxPacket2[100];				/* 接收数据包数组，格式 "@MSG\r\n" */
uint8_t Serial_RxFlag2;					/* 接收数据包标志位 */

/* FreeRTOS 任务句柄 (由 main.c 定义) */
extern TaskHandle_t xVoiceCommTaskHandle;

/**
  * 函    数：串口2初始化 (语音模块)
  */
void Serial2_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 9600;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART2, &USART_InitStructure);
	
	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
	
	/* FreeRTOS 要求使用 NVIC_PriorityGroup_4，在 main.c 中已配置 */
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;  /* 优先级 5，可调用 FreeRTOS API */
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&NVIC_InitStructure);
	
	USART_Cmd(USART2, ENABLE);
}

void Serial2_SendByte(uint8_t Byte)
{
	USART_SendData(USART2, Byte);
	while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
}

void Serial2_SendArray(uint8_t *Array, uint16_t Length)
{
	uint16_t i;
	for (i = 0; i < Length; i ++)
	{
		Serial2_SendByte(Array[i]);
	}
}

void Serial2_SendString(char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i ++)
	{
		Serial2_SendByte(String[i]);
	}
}

uint32_t Serial_Pow2(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y --)
	{
		Result *= X;
	}
	return Result;
}

void Serial2_SendNumber(uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i ++)
	{
		Serial2_SendByte(Number / Serial_Pow2(10, Length - i - 1) % 10 + '0');
	}
}

void Serial2_Printf(char *format, ...)
{
	char String[100];
	va_list arg;
	va_start(arg, format);
	vsprintf(String, format, arg);
	va_end(arg);
	Serial2_SendString(String);
}

/**
  * 函    数：USART2 中断处理函数
  *         接收语音模块数据包，通过 FreeRTOS 任务通知唤醒语音通信任务
  */
void USART2_IRQHandler(void)
{
	static uint8_t RxState2 = 0;
	static uint8_t pRxPacket2 = 0;
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	
	if (USART_GetITStatus(USART2, USART_IT_RXNE) == SET)
	{
		uint8_t RxData = USART_ReceiveData(USART2);
		
		if (RxState2 == 0)
		{
			if (RxData == '@' && Serial_RxFlag2 == 0)
			{
				RxState2 = 1;
				pRxPacket2 = 0;
			}
		}
		else if (RxState2 == 1)
		{
			if (RxData == '\r')
			{
				RxState2 = 2;
			}
			else
			{
				Serial_RxPacket2[pRxPacket2] = RxData;
				pRxPacket2 ++;
			}
		}
		else if (RxState2 == 2)
		{
			if (RxData == '\n')
			{
				RxState2 = 0;
				Serial_RxPacket2[pRxPacket2] = '\0';
				Serial_RxFlag2 = 1;
				
				/* 通知语音通信任务处理数据 */
				if (xVoiceCommTaskHandle != NULL)
				{
					vTaskNotifyGiveFromISR(xVoiceCommTaskHandle, &xHigherPriorityTaskWoken);
				}
			}
		}
		
		USART_ClearITPendingBit(USART2, USART_IT_RXNE);
	}
	
	portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}