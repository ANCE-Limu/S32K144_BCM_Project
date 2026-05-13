/**
 * @file freertos_config.h
 * @brief FreeRTOS配置文件
 * @details 针对S32K144车载BCM项目的FreeRTOS配置
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.0.0
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "device_registers.h"

/*==================================================================================================
*                              FreeRTOS基础配置
==================================================================================================*/

/* 使用抢占式调度器 */
#define configUSE_PREEMPTION                    1

/* 使用空闲钩子函数 */
#define configUSE_IDLE_HOOK                     1

/* 使用时钟节拍钩子函数 */
#define configUSE_TICK_HOOK                     1

/* CPU时钟频率 (Hz) - S32K144运行在80MHz */
#define configCPU_CLOCK_HZ                      80000000UL

/* 时钟节拍频率 (Hz) - 1ms节拍 */
#define configTICK_RATE_HZ                      1000UL

/* 最大任务优先级数量 */
#define configMAX_PRIORITIES                    8

/* 最小栈大小 (words) */
#define configMINIMAL_STACK_SIZE                128

/* 堆大小 (bytes) - 为车载应用预留足够内存 */
#define configTOTAL_HEAP_SIZE                   (20 * 1024)

/* 任务名称最大长度 */
#define configMAX_TASK_NAME_LEN                 16

/* 使用跟踪功能 */
#define configUSE_TRACE_FACILITY                1

/* 使用16位时钟节拍计数器 */
#define configUSE_16_BIT_TICKS                  0

/* 空闲任务应该让出CPU */
#define configIDLE_SHOULD_YIELD                 1

/*==================================================================================================
*                              FreeRTOS同步对象配置
==================================================================================================*/

/* 使用互斥量 */
#define configUSE_MUTEXES                       1

/* 使用递归互斥量 */
#define configUSE_RECURSIVE_MUTEXES             1

/* 使用计数信号量 */
#define configUSE_COUNTING_SEMAPHORES           1

/* 使用队列集 */
#define configUSE_QUEUE_SETS                    1

/* 使用时间片轮转 */
#define configUSE_TIME_SLICING                  1

/* 使用新的任务通知API */
#define configUSE_TASK_NOTIFICATIONS            1

/*==================================================================================================
*                              FreeRTOS内存管理配置
==================================================================================================*/

/* 支持动态内存分配 */
#define configSUPPORT_DYNAMIC_ALLOCATION        1

/* 支持静态内存分配 */
#define configSUPPORT_STATIC_ALLOCATION         1

/* 检查栈溢出 - 方法2（更全面的检查） */
#define configCHECK_FOR_STACK_OVERFLOW          2

/* 使用malloc失败钩子函数 */
#define configUSE_MALLOC_FAILED_HOOK            1

/*==================================================================================================
*                              FreeRTOS运行时统计配置
==================================================================================================*/

/* 生成运行时统计信息 */
#define configGENERATE_RUN_TIME_STATS           1

/* 运行时统计时钟配置 */
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS() do { \
    /* 使用SysTick作为运行时统计时钟 */ \
} while(0)

#define portGET_RUN_TIME_COUNTER_VALUE()        xTaskGetTickCount()

/*==================================================================================================
*                              FreeRTOS协程配置
==================================================================================================*/

/* 使用协程 */
#define configUSE_CO_ROUTINES                   0

/* 最大协程优先级 */
#define configMAX_CO_ROUTINE_PRIORITIES         2

/*==================================================================================================
*                              FreeRTOS软件定时器配置
==================================================================================================*/

/* 使用软件定时器 */
#define configUSE_TIMERS                        1

/* 定时器任务优先级 */
#define configTIMER_TASK_PRIORITY               (configMAX_PRIORITIES - 1)

/* 定时器队列长度 */
#define configTIMER_QUEUE_LENGTH                10

/* 定时器任务栈大小 */
#define configTIMER_TASK_STACK_DEPTH            256

/*==================================================================================================
*                              FreeRTOS API包含配置
==================================================================================================*/

/* 包含vTaskPrioritySet API */
#define INCLUDE_vTaskPrioritySet                1

/* 包含uxTaskPriorityGet API */
#define INCLUDE_uxTaskPriorityGet               1

/* 包含vTaskDelete API */
#define INCLUDE_vTaskDelete                     1

/* 包含vTaskSuspend API */
#define INCLUDE_vTaskSuspend                    1

/* 包含vTaskDelayUntil API */
#define INCLUDE_vTaskDelayUntil                 1

/* 包含vTaskDelay API */
#define INCLUDE_vTaskDelay                      1

/* 包含xTaskGetSchedulerState API */
#define INCLUDE_xTaskGetSchedulerState          1

/* 包含xTaskGetCurrentTaskHandle API */
#define INCLUDE_xTaskGetCurrentTaskHandle       1

/* 包含uxTaskGetStackHighWaterMark API */
#define INCLUDE_uxTaskGetStackHighWaterMark     1

/* 包含xTaskGetIdleTaskHandle API */
#define INCLUDE_xTaskGetIdleTaskHandle          1

/* 包含eTaskGetState API */
#define INCLUDE_eTaskGetState                   1

/* 包含xEventGroupSetBitFromISR API */
#define INCLUDE_xEventGroupSetBitFromISR        1

/* 包含xTimerPendFunctionCall API */
#define INCLUDE_xTimerPendFunctionCall          1

/* 包含xTaskAbortDelay API */
#define INCLUDE_xTaskAbortDelay                 1

/* 包含xTaskGetHandle API */
#define INCLUDE_xTaskGetHandle                  1

/* 包含xTaskResumeFromISR API */
#define INCLUDE_xTaskResumeFromISR              1

/*==================================================================================================
*                              车载应用特定配置
==================================================================================================*/

/* 车载应用任务优先级定义 */
#define configPRIORITY_SAFETY_MONITOR           (configMAX_PRIORITIES - 1)  /* 最高优先级 */
#define configPRIORITY_CAN_COMM                 (configMAX_PRIORITIES - 2)  /* CAN通信 */
#define configPRIORITY_SENSOR_COLLECT           (configMAX_PRIORITIES - 3)  /* 传感器采集 */
#define configPRIORITY_BODY_CONTROL             (configMAX_PRIORITIES - 4)  /* 车身控制 */
#define configPRIORITY_DIAGNOSTIC               (configMAX_PRIORITIES - 5)  /* 诊断服务 */
#define configPRIORITY_HMI_DISPLAY              (configMAX_PRIORITIES - 6)  /* 人机界面 */

/* 车载应用任务栈大小定义 */
#define configSTACK_SIZE_SAFETY_MONITOR         256
#define configSTACK_SIZE_CAN_COMM               512
#define configSTACK_SIZE_SENSOR_COLLECT         256
#define configSTACK_SIZE_BODY_CONTROL           256
#define configSTACK_SIZE_DIAGNOSTIC             512
#define configSTACK_SIZE_HMI_DISPLAY            256

/* 车载应用队列长度定义 */
#define configQUEUE_LENGTH_CAN_RX               20
#define configQUEUE_LENGTH_CAN_TX               10
#define configQUEUE_LENGTH_SENSOR_DATA          5
#define configQUEUE_LENGTH_DIAGNOSTIC           10

/*==================================================================================================
*                              中断优先级配置
==================================================================================================*/

/* 系统调用中断优先级 */
#define configKERNEL_INTERRUPT_PRIORITY         (15 << 4)

/* 最高系统调用中断优先级 */
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    (5 << 4)

/* 断言定义 */
#define configASSERT(x) if((x) == 0) { \
    taskDISABLE_INTERRUPTS(); \
    for(;;); \
}

/*==================================================================================================
*                              调试和测试配置
==================================================================================================*/

/* 启用调试模式 */
#ifdef DEBUG
    #define configUSE_DEBUG_PRINTF              1
    #define configPRINTF(x)                     printf x
#else
    #define configUSE_DEBUG_PRINTF              0
    #define configPRINTF(x)
#endif

/* 启用任务标签功能 */
#define configUSE_APPLICATION_TASK_TAG          1

/* 启用可视化跟踪 */
#define configUSE_VISUALISATION_TRACE           0

/*==================================================================================================
*                              ISO26262安全相关配置
==================================================================================================*/

/* 启用安全监控 */
#define configENABLE_SAFETY_MONITORING          1

/* 看门狗超时时间 (ms) */
#define configWATCHDOG_TIMEOUT_MS               1000

/* 任务监控超时时间 (ms) */
#define configTASK_MONITOR_TIMEOUT_MS           100

/* 安全状态检查周期 (ms) */
#define configSAFETY_CHECK_PERIOD_MS            10

/*==================================================================================================
*                              钩子函数声明
==================================================================================================*/

/* 空闲钩子函数 */
void vApplicationIdleHook(void);

/* 时钟节拍钩子函数 */
void vApplicationTickHook(void);

/* 栈溢出钩子函数 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);

/* 内存分配失败钩子函数 */
void vApplicationMallocFailedHook(void);

/* 守护任务启动钩子函数 */
void vApplicationDaemonTaskStartupHook(void);

/*==================================================================================================
*                              中断服务程序定义
==================================================================================================*/

/* SysTick中断服务程序 */
#define xPortSysTickHandler                     SysTick_Handler

/* PendSV中断服务程序 */
#define xPortPendSVHandler                      PendSV_Handler

/* SVC中断服务程序 */
#define vPortSVCHandler                         SVC_Handler

/*==================================================================================================
*                              编译器特定配置
==================================================================================================*/

/* 强制内联 */
#define portFORCE_INLINE                        __forceinline

/* 内存屏障 */
#define portMEMORY_BARRIER()                    __asm volatile("" ::: "memory")

/*==================================================================================================
*                              车载特定宏定义
==================================================================================================*/

/* 车载任务创建宏 */
#define CREATE_AUTOMOTIVE_TASK(name, function, priority, stack_size) \
    xTaskCreate(function, name, stack_size, NULL, priority, NULL)

/* 车载队列创建宏 */
#define CREATE_AUTOMOTIVE_QUEUE(length, item_size) \
    xQueueCreate(length, item_size)

/* 车载信号量创建宏 */
#define CREATE_AUTOMOTIVE_SEMAPHORE() \
    xSemaphoreCreateBinary()

/* 车载互斥量创建宏 */
#define CREATE_AUTOMOTIVE_MUTEX() \
    xSemaphoreCreateMutex()

#endif /* FREERTOS_CONFIG_H */

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/