/**
  ******************************************************************************
  * @file    stm32f10x_it.c
  * @brief   Main Interrupt Service Routines.
  *          FreeRTOS 接管了 SVC_Handler / PendSV_Handler / SysTick_Handler，
  *          此处不再定义，由 FreeRTOS port.c 提供。
  ******************************************************************************
  */

#include "stm32f10x_it.h"

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
  while (1)
  {
  }
}

void MemManage_Handler(void)
{
  while (1)
  {
  }
}

void BusFault_Handler(void)
{
  while (1)
  {
  }
}

void UsageFault_Handler(void)
{
  while (1)
  {
  }
}

void DebugMon_Handler(void)
{
}

/*
 * 以下三个中断处理函数由 FreeRTOS 接管，请勿在此定义:
 *   SVC_Handler      → FreeRTOS port.c (vPortSVCHandler)
 *   PendSV_Handler   → FreeRTOS port.c (xPortPendSVHandler)
 *   SysTick_Handler  → FreeRTOS port.c (xPortSysTickHandler)
 *
 * USART1 / USART2 中断处理函数在 Serial.c / Serial2.c 中定义
 */