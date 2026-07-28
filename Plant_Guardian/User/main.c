/**
  ******************************************************************************
  * @file    main.c
  * @brief   蔬菜大棚智能养护终端 - FreeRTOS 多任务主程序
  * @author  zj
  * @version FreeRTOS V11.1.0
  *
  * 任务划分:
  *   SensorTask     (优先级 3, 周期 2s)    - 传感器数据采集
  *   ControlTask    (优先级 2, 周期 1s)    - 自动控制逻辑
  *   BTCommTask     (优先级 2, 事件驱动)    - 蓝牙指令处理
  *   VoiceCommTask  (优先级 2, 事件驱动)    - 语音指令处理
  *   DisplayTask    (优先级 1, 周期 500ms) - OLED 刷新
  *   WatchdogTask   (优先级 1, 周期 60s)   - 超时自动恢复
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "string.h"
#include <math.h>
#include <stdlib.h>

/* FreeRTOS */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* 系统服务 */
#include "Delay.h"
#include "MyRTC.h"

/* 硬件驱动 */
#include "LED.h"
#include "bump.h"
#include "OLED.h"
#include "Serial.h"
#include "Serial2.h"
#include "GY30.h"
#include "Soil.h"
#include "DHT11.h"

/*===========================================================================
 * 全局变量 - 传感器数据 (Cortex-M3 32位读写原子，volatile 保证可见性)
 *===========================================================================*/
volatile uint8_t  g_temp      = 0;
volatile uint8_t  g_humi      = 0;
volatile uint8_t  g_temp2     = 0;
volatile uint8_t  g_humi2     = 0;
volatile float    g_light     = 0.0f;
volatile float    g_Soil_humi = 0.0f;

/*===========================================================================
 * 全局变量 - 系统状态
 *===========================================================================*/
volatile uint8_t  g_Auto_flag   = 1;     /* 自动模式标志 */
volatile uint32_t g_manual_time = 0;     /* 手动模式开始时间 */

/*===========================================================================
 * 互斥锁 - 保护模式切换
 *===========================================================================*/
SemaphoreHandle_t xModeMutex = NULL;

/*===========================================================================
 * 任务句柄 (供 ISR 使用 task notification)
 *===========================================================================*/
TaskHandle_t xBTCommTaskHandle    = NULL;
TaskHandle_t xVoiceCommTaskHandle = NULL;

/*===========================================================================
 * 函数声明
 *===========================================================================*/
static void prvSensorTask( void *pvParameters );
static void prvControlTask( void *pvParameters );
static void prvBTCommTask( void *pvParameters );
static void prvVoiceCommTask( void *pvParameters );
static void prvDisplayTask( void *pvParameters );
static void prvWatchdogTask( void *pvParameters );

/*===========================================================================
 * 硬件初始化
 *===========================================================================*/
static void prvHardwareInit( void )
{
    /* FreeRTOS 要求 NVIC 优先级分组为 4 (全部用于抢占优先级) */
    NVIC_PriorityGroupConfig( NVIC_PriorityGroup_4 );

    MyRTC_Init();

    LED_Init();
    Bump_Init();

    OLED_Init();
    Serial_Init();
    Serial2_Init();

    GY30_Init();
    Soil_Init();
    DHT11_Init();

    /* OLED 显示框架 */
    OLED_ShowString( 1, 1,  "lx" );
    OLED_ShowString( 1, 9,  "soil:" );
    OLED_ShowChar( 1, 16, '%' );
    OLED_ShowString( 2, 1,  "te:" );
    OLED_ShowString( 2, 8,  "hu:" );
    OLED_ShowString( 2, 15, "%" );
    OLED_ShowString( 3, 1,  "Rx:" );
    OLED_ShowString( 4, 1,  "Tx:" );

    /* 首次读取传感器 */
    Single_Write_BH1750( Continuously_H_Resolution_Mode );
    DHT11_Receive_Data( (uint8_t *)&g_temp, (uint8_t *)&g_temp2,
                        (uint8_t *)&g_humi, (uint8_t *)&g_humi2 );
    Delay_ms( 120 );
    g_light = Multiple_read_BH1750();
    g_Soil_humi = Soil_humidity();
}

/*===========================================================================
 * 主函数 - 创建任务并启动调度器
 *===========================================================================*/
int main( void )
{
    prvHardwareInit();

    /* 创建互斥锁 */
    xModeMutex = xSemaphoreCreateMutex();

    /* 创建任务 */
    xTaskCreate( prvSensorTask,    "Sensor",   128, NULL, 3, NULL );
    xTaskCreate( prvControlTask,   "Control",  128, NULL, 2, NULL );
    xTaskCreate( prvBTCommTask,    "BTComm",   256, NULL, 2, &xBTCommTaskHandle );
    xTaskCreate( prvVoiceCommTask, "VoiceComm",256, NULL, 2, &xVoiceCommTaskHandle );
    xTaskCreate( prvDisplayTask,   "Display",  128, NULL, 1, NULL );
    xTaskCreate( prvWatchdogTask,  "Watchdog", 64,  NULL, 1, NULL );

    /* 启动调度器 */
    vTaskStartScheduler();

    /* 正常情况下不会运行到这里 */
    for( ;; );
}

/*===========================================================================
 * SensorTask - 传感器数据采集 (优先级 3, 周期 2s)
 *===========================================================================*/
static void prvSensorTask( void *pvParameters )
{
    ( void ) pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for( ;; )
    {
        /* DHT11 温湿度 */
        DHT11_Receive_Data( (uint8_t *)&g_temp, (uint8_t *)&g_temp2,
                            (uint8_t *)&g_humi, (uint8_t *)&g_humi2 );

        /* BH1750 光照强度 */
        Single_Write_BH1750( Continuously_H_Resolution_Mode );
        Delay_ms( 120 );
        g_light = Multiple_read_BH1750();

        /* 土壤湿度 */
        g_Soil_humi = Soil_humidity();

        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( 2000 ) );
    }
}

/*===========================================================================
 * ControlTask - 自动控制逻辑 (优先级 2, 周期 1s)
 *===========================================================================*/
static void prvControlTask( void *pvParameters )
{
    ( void ) pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for( ;; )
    {
        if( xSemaphoreTake( xModeMutex, portMAX_DELAY ) == pdTRUE )
        {
            uint8_t auto_mode = g_Auto_flag;

            if( auto_mode == 1 )
            {
                /* 土壤湿度控制水泵 */
                if( g_Soil_humi <= 20.0f )
                {
                    Bump_ON();
                }
                if( g_Soil_humi >= 60.0f )
                {
                    Bump_OFF();
                }

                /* 光照强度控制补光灯 */
                if( g_light <= 1000.0f )
                {
                    LED1_ON();
                    LED2_ON();
                }
                if( g_light > 1000.0f )
                {
                    LED1_OFF();
                    LED2_OFF();
                }
            }

            xSemaphoreGive( xModeMutex );
        }

        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( 1000 ) );
    }
}

/*===========================================================================
 * BTCommTask - 蓝牙指令处理 (优先级 2, 事件驱动)
 * 通过 USART1 ISR 的 task notification 唤醒
 *===========================================================================*/
static void prvBTCommTask( void *pvParameters )
{
    ( void ) pvParameters;

    for( ;; )
    {
        /* 等待 ISR 发来的通知 (收到完整数据包) */
        ulTaskNotifyTake( pdTRUE, portMAX_DELAY );

        OLED_ShowString( 3, 1, "Rx:             " );
        OLED_ShowString( 3, 4, Serial_RxPacket );

        char *Tag = strtok( Serial_RxPacket, "," );

        if( strcmp( Tag, "key" ) == 0 )
        {
            char *Name   = strtok( NULL, "," );
            char *Action = strtok( NULL, "," );

            /* ---- 补光灯 ---- */
            if( strcmp( Name, "OLED" ) == 0 && strcmp( Action, "up" ) == 0 )
            {
                xSemaphoreTake( xModeMutex, portMAX_DELAY );
                g_Auto_flag = 0;
                MyRTC_ReadTime();
                g_manual_time = MyRTC_Time[4] * 60 + MyRTC_Time[5];
                xSemaphoreGive( xModeMutex );
                printf( "OLED_ON\r\n" );
                LED1_ON();
                LED2_ON();
            }
            else if( strcmp( Name, "OLED" ) == 0 && strcmp( Action, "down" ) == 0 )
            {
                xSemaphoreTake( xModeMutex, portMAX_DELAY );
                g_Auto_flag = 0;
                MyRTC_ReadTime();
                g_manual_time = MyRTC_Time[4] * 60 + MyRTC_Time[5];
                xSemaphoreGive( xModeMutex );
                printf( "LED_OFF\r\n" );
                LED1_OFF();
                LED2_OFF();
            }

            /* ---- 水泵 ---- */
            else if( strcmp( Name, "BUMP" ) == 0 && strcmp( Action, "up" ) == 0 )
            {
                xSemaphoreTake( xModeMutex, portMAX_DELAY );
                g_Auto_flag = 0;
                MyRTC_ReadTime();
                g_manual_time = MyRTC_Time[4] * 60 + MyRTC_Time[5];
                xSemaphoreGive( xModeMutex );
                printf( "BUMP_ON\r\n" );
                Bump_ON();
            }
            else if( strcmp( Name, "BUMP" ) == 0 && strcmp( Action, "down" ) == 0 )
            {
                xSemaphoreTake( xModeMutex, portMAX_DELAY );
                g_Auto_flag = 0;
                MyRTC_ReadTime();
                g_manual_time = MyRTC_Time[4] * 60 + MyRTC_Time[5];
                xSemaphoreGive( xModeMutex );
                printf( "BUMP_OFF\r\n" );
                Bump_OFF();
            }

            /* ---- 温度查询 ---- */
            else if( strcmp( Name, "TEMP" ) == 0 && strcmp( Action, "up" ) == 0 )
            {
                printf( "[display,0,0,TEMP:%03d,18]", g_temp );
                printf( "[display,90,0,摄氏度]" );
            }
            else if( strcmp( Name, "TEMP" ) == 0 && strcmp( Action, "down" ) == 0 )
            {
                printf( "[display,0,0,                 ]" );
            }

            /* ---- 土壤湿度查询 ---- */
            else if( strcmp( Name, "HUMI" ) == 0 && strcmp( Action, "up" ) == 0 )
            {
                printf( "[display,0,30,HUMI:%.0f,18]", g_Soil_humi );
                printf( "[display,80,30,/100]" );
            }
            else if( strcmp( Name, "HUMI" ) == 0 && strcmp( Action, "down" ) == 0 )
            {
                printf( "[display,0,30,                 ]" );
            }

            /* ---- 光照查询 ---- */
            else if( strcmp( Name, "LIGHT" ) == 0 && strcmp( Action, "up" ) == 0 )
            {
                printf( "[display,0,60,LIGHT:%.0f,18]", g_light );
                printf( "[display,90,60,LX" );
            }
            else if( strcmp( Name, "LIGHT" ) == 0 && strcmp( Action, "down" ) == 0 )
            {
                printf( "[display,0,60,                 ]" );
            }

            /* ---- 模式切换 ---- */
            else if( strcmp( Name, "AUTO" ) == 0 && strcmp( Action, "up" ) == 0 )
            {
                xSemaphoreTake( xModeMutex, portMAX_DELAY );
                g_Auto_flag = 1;
                xSemaphoreGive( xModeMutex );
                printf( "Auto_flag=1\r\n" );
            }
            else if( strcmp( Name, "AUTO" ) == 0 && strcmp( Action, "down" ) == 0 )
            {
                xSemaphoreTake( xModeMutex, portMAX_DELAY );
                g_Auto_flag = 0;
                xSemaphoreGive( xModeMutex );
                printf( "Auto_flag=0\r\n" );
            }
        }

        Serial_RxFlag = 0;
    }
}

/*===========================================================================
 * VoiceCommTask - 语音指令处理 (优先级 2, 事件驱动)
 * 通过 USART2 ISR 的 task notification 唤醒
 *===========================================================================*/
static void prvVoiceCommTask( void *pvParameters )
{
    ( void ) pvParameters;

    for( ;; )
    {
        /* 等待 ISR 发来的通知 */
        ulTaskNotifyTake( pdTRUE, portMAX_DELAY );

        OLED_ShowString( 3, 1, "Rx:             " );
        OLED_ShowString( 3, 5, Serial_RxPacket2 );

        /* ---- 补光灯 ---- */
        if( strcmp( Serial_RxPacket2, "led_on" ) == 0 )
        {
            xSemaphoreTake( xModeMutex, portMAX_DELAY );
            g_Auto_flag = 0;
            MyRTC_ReadTime();
            g_manual_time = MyRTC_Time[4] * 60 + MyRTC_Time[5];
            xSemaphoreGive( xModeMutex );
            LED1_ON();
            LED2_ON();
            Serial2_SendString( "LED_ON_OK\r\n" );
            OLED_ShowString( 4, 4, "Tx:         " );
            OLED_ShowString( 4, 4, "LED_ON_OK" );
        }
        else if( strcmp( Serial_RxPacket2, "led_off" ) == 0 )
        {
            xSemaphoreTake( xModeMutex, portMAX_DELAY );
            g_Auto_flag = 0;
            MyRTC_ReadTime();
            g_manual_time = MyRTC_Time[4] * 60 + MyRTC_Time[5];
            xSemaphoreGive( xModeMutex );
            LED1_OFF();
            LED2_OFF();
            Serial2_SendString( "LED_OFF_OK\r\n" );
            OLED_ShowString( 4, 4, "Tx:         " );
            OLED_ShowString( 4, 4, "LED_OFF_OK" );
        }

        /* ---- 水泵 ---- */
        else if( strcmp( Serial_RxPacket2, "bump_on" ) == 0 )
        {
            xSemaphoreTake( xModeMutex, portMAX_DELAY );
            g_Auto_flag = 0;
            MyRTC_ReadTime();
            g_manual_time = MyRTC_Time[4] * 60 + MyRTC_Time[5];
            xSemaphoreGive( xModeMutex );
            Bump_ON();
            Serial2_SendString( "bump_on_OK\r\n" );
            OLED_ShowString( 4, 4, "Tx:         " );
            OLED_ShowString( 4, 4, "bump_on_OK" );
        }
        else if( strcmp( Serial_RxPacket2, "bump_off" ) == 0 )
        {
            xSemaphoreTake( xModeMutex, portMAX_DELAY );
            g_Auto_flag = 0;
            MyRTC_ReadTime();
            g_manual_time = MyRTC_Time[4] * 60 + MyRTC_Time[5];
            xSemaphoreGive( xModeMutex );
            Bump_OFF();
            Serial2_SendString( "bump_off_OK\r\n" );
            OLED_ShowString( 4, 4, "Tx:         " );
            OLED_ShowString( 4, 4, "bump_off_OK" );
        }

        /* ---- 温度播报 ---- */
        else if( strcmp( Serial_RxPacket2, "temperature" ) == 0 )
        {
            Serial2_Printf( "%d\r\n", g_temp );
            Delay_ms( 1000 );
            Serial2_Printf( "%d\r\n", g_temp );
        }

        /* ---- 湿度播报 ---- */
        else if( strcmp( Serial_RxPacket2, "humidity" ) == 0 )
        {
            Serial2_Printf( "%.0f", g_Soil_humi );
            Delay_ms( 1000 );
            Serial2_Printf( "%.0f", g_Soil_humi );
        }

        /* ---- 光照播报 ---- */
        else if( strcmp( Serial_RxPacket2, "light" ) == 0 )
        {
            Serial2_Printf( "%.0f", g_light );
            Delay_ms( 1000 );
            Serial2_Printf( "%.0f", g_light );
        }

        /* ---- 未知指令 ---- */
        else
        {
            Serial2_SendString( "ERROR_COMMAND\r\n" );
            OLED_ShowString( 4, 4, "                " );
            OLED_ShowString( 4, 4, "ERROR_COMMAND" );
        }

        Serial_RxFlag2 = 0;
    }
}

/*===========================================================================
 * DisplayTask - OLED 显示刷新 (优先级 1, 周期 500ms)
 *===========================================================================*/
static void prvDisplayTask( void *pvParameters )
{
    ( void ) pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for( ;; )
    {
        OLED_ShowNum( 2, 4,  g_temp,      3 );
        OLED_ShowNum( 2, 11, g_humi,      3 );
        OLED_ShowNum( 1, 14, (uint32_t)g_Soil_humi, 2 );
        OLED_ShowNum( 1, 3,  (uint32_t)g_light,     5 );

        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( 500 ) );
    }
}

/*===========================================================================
 * WatchdogTask - 手动模式超时自动恢复 (优先级 1, 周期 60s)
 *===========================================================================*/
static void prvWatchdogTask( void *pvParameters )
{
    ( void ) pvParameters;
    uint32_t current_time;

    for( ;; )
    {
        if( xSemaphoreTake( xModeMutex, portMAX_DELAY ) == pdTRUE )
        {
            if( g_Auto_flag == 0 )
            {
                MyRTC_ReadTime();
                current_time = MyRTC_Time[4] * 60 + MyRTC_Time[5];

                if( current_time >= g_manual_time )
                {
                    if( ( current_time - g_manual_time ) >= 60 )
                    {
                        g_Auto_flag = 1;
                    }
                }
                else
                {
                    if( ( current_time + 60 * 60 - g_manual_time ) >= 60 )
                    {
                        g_Auto_flag = 1;
                    }
                }
            }

            /* 自动模式恢复时通知语音模块 */
            if( ( g_Auto_flag == 1 ) && ( g_manual_time != 0 ) )
            {
                g_manual_time = 0;
                Serial2_Printf( "%d\r\n", 70000 );
            }

            xSemaphoreGive( xModeMutex );
        }

        vTaskDelay( pdMS_TO_TICKS( 60000 ) );
    }
}