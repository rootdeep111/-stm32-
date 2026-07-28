/*
 * FreeRTOS Kernel V11.1.0
 * 蔬菜大棚智能养护终端 - FreeRTOS 配置文件
 * 目标芯片: STM32F103C8T6 (Cortex-M3, 72MHz, 64KB Flash / 20KB SRAM)
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*-----------------------------------------------------------
 * 将 FreeRTOS 中断处理函数映射到 STM32 启动文件中的标准名称
 * 这样 FreeRTOS 的 vPortSVCHandler / xPortPendSVHandler / xPortSysTickHandler
 * 会覆盖启动文件中同名的弱符号定义
 *----------------------------------------------------------*/
#define vPortSVCHandler         SVC_Handler
#define xPortPendSVHandler      PendSV_Handler
#define xPortSysTickHandler     SysTick_Handler

/*-----------------------------------------------------------
 * 硬件描述
 *----------------------------------------------------------*/
#define configCPU_CLOCK_HZ                      ( ( unsigned long ) 72000000 )   /* 72MHz 系统时钟 */
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 )          /* 1ms 滴答周期 */

/*-----------------------------------------------------------
 * 调度行为配置
 *----------------------------------------------------------*/
#define configUSE_PREEMPTION                    1       /* 抢占式调度 */
#define configUSE_TIME_SLICING                  1       /* 同优先级时间片轮转 */
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1       /* 硬件 CLZ 指令优化任务选择 */
#define configUSE_TICKLESS_IDLE                 0       /* 不使用低功耗 tickless 模式 */
#define configMAX_PRIORITIES                    7       /* 最大优先级数 (0~6) */
#define configMINIMAL_STACK_SIZE                ( ( unsigned short ) 128 ) /* 最小任务栈 (字) */
#define configMAX_TASK_NAME_LEN                 16      /* 任务名最大长度 */
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS /* 32位 tick */
#define configIDLE_SHOULD_YIELD                 1       /* 空闲任务主动让出 CPU */
#define configTASK_NOTIFICATION_ARRAY_ENTRIES   1
#define configQUEUE_REGISTRY_SIZE               0
#define configENABLE_BACKWARD_COMPATIBILITY     0
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 0
#define configUSE_MINI_LIST_ITEM                1
#define configSTACK_DEPTH_TYPE                  size_t
#define configMESSAGE_BUFFER_LENGTH_TYPE        size_t
#define configHEAP_CLEAR_MEMORY_ON_FREE         1
#define configSTATS_BUFFER_MAX_LENGTH           0xFFFF
#define configUSE_NEWLIB_REENTRANT              0

/*-----------------------------------------------------------
 * 软件定时器
 *----------------------------------------------------------*/
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               ( configMAX_PRIORITIES - 1 )
#define configTIMER_TASK_STACK_DEPTH            configMINIMAL_STACK_SIZE
#define configTIMER_QUEUE_LENGTH                10

/*-----------------------------------------------------------
 * 事件组 / 流缓冲区
 *----------------------------------------------------------*/
#define configUSE_EVENT_GROUPS                  1
#define configUSE_STREAM_BUFFERS                1

/*-----------------------------------------------------------
 * 内存管理 - heap_4.c
 *----------------------------------------------------------*/
#define configSUPPORT_STATIC_ALLOCATION         1
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) 8192 )   /* 8KB 堆 */
#define configAPPLICATION_ALLOCATED_HEAP        0
#define configSTACK_ALLOCATION_FROM_SEPARATE_HEAP 0
#define configENABLE_HEAP_PROTECTOR             0

/*-----------------------------------------------------------
 * 中断嵌套配置 (STM32 Cortex-M3 NVIC: 4位优先级)
 * configKERNEL_INTERRUPT_PRIORITY = 255 (最低优先级)
 * configMAX_SYSCALL_INTERRUPT_PRIORITY = 191 (优先级 11)
 * 优先级 0~10 的中断可以调用 FreeRTOS API (FromISR 版本)
 *----------------------------------------------------------*/
#define configKERNEL_INTERRUPT_PRIORITY         255
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    191
#define configMAX_API_CALL_INTERRUPT_PRIORITY   191

/*-----------------------------------------------------------
 * 钩子函数
 *----------------------------------------------------------*/
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configUSE_MALLOC_FAILED_HOOK            0
#define configUSE_DAEMON_TASK_STARTUP_HOOK      0
#define configUSE_SB_COMPLETED_CALLBACK         0
#define configCHECK_FOR_STACK_OVERFLOW          2       /* 栈溢出检测 (方法2) */

/*-----------------------------------------------------------
 * 运行统计
 *----------------------------------------------------------*/
#define configGENERATE_RUN_TIME_STATS           0
#define configUSE_TRACE_FACILITY                0
#define configUSE_STATS_FORMATTING_FUNCTIONS    0

/*-----------------------------------------------------------
 * 协程
 *----------------------------------------------------------*/
#define configUSE_CO_ROUTINES                   0
#define configMAX_CO_ROUTINE_PRIORITIES         1

/*-----------------------------------------------------------
 * 断言
 *----------------------------------------------------------*/
#define configASSERT( x )                       \
    if( ( x ) == 0 )                            \
    {                                           \
        taskDISABLE_INTERRUPTS();               \
        for( ; ; );                             \
    }

/*-----------------------------------------------------------
 * 中断处理安装检查 (使用 #define 映射时需关闭)
 *----------------------------------------------------------*/
#define configCHECK_HANDLER_INSTALLATION        0

/*-----------------------------------------------------------
 * 功能开关
 *----------------------------------------------------------*/
#define configUSE_TASK_NOTIFICATIONS            1
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_QUEUE_SETS                    0
#define configUSE_APPLICATION_TASK_TAG          0

/*-----------------------------------------------------------
 * API 函数包含
 *----------------------------------------------------------*/
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xResumeFromISR                  1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     0
#define INCLUDE_xTaskGetIdleTaskHandle          0
#define INCLUDE_eTaskGetState                   0
#define INCLUDE_xEventGroupSetBitFromISR        1
#define INCLUDE_xTimerPendFunctionCall          0
#define INCLUDE_xTaskAbortDelay                 0
#define INCLUDE_xTaskGetHandle                  0
#define INCLUDE_xTaskResumeFromISR              1

#endif /* FREERTOS_CONFIG_H */