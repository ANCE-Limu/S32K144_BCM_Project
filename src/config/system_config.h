/**
 * @file system_config.h
 * @brief S32K144 BCM系统配置头文件
 * @details 包含系统级配置参数和常量定义，遵循品智科技例程标准
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.1.0
 */

#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "Std_Types.h"

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/* LED控制宏定义，采用低电平点亮，遵循品智科技例程标准 */
#define LED1(x)  PINS_DRV_WritePin(PTD, 16, !x);
#define LED2(x)  PINS_DRV_WritePin(PTD, 15, !x);
#define LED3(x)  PINS_DRV_WritePin(PTD, 1,  !x);
#define LED4(x)  PINS_DRV_WritePin(PTD, 0,  !x);

/* 系统时钟配置 */
#define SYSTEM_CLOCK_FREQ_MHZ           80U     /* 系统时钟频率 80MHz */

/* FreeRTOS任务优先级配置 */
#define TASK_PRIORITY_SAFETY_MONITOR    15U     /* 安全监控任务优先级（最高） */
#define TASK_PRIORITY_CAN_COMM          14U     /* CAN通信任务优先级 */
#define TASK_PRIORITY_SENSOR            14U     /* 传感器采集任务优先级 */
#define TASK_PRIORITY_ACTUATOR          14U     /* 执行器控制任务优先级 */
#define TASK_PRIORITY_LIN_COMM          14U     /* LIN通信任务优先级 */
#define TASK_PRIORITY_DIAGNOSTIC        13U     /* 诊断任务优先级 */
#define TASK_PRIORITY_HMI               12U     /* HMI任务优先级（最低） */

/* FreeRTOS任务栈大小配置 - 针对车载应用优化 */
#define TASK_STACK_SIZE_SAFETY_MONITOR  256U    /* 安全监控任务栈大小 (1KB) */
#define TASK_STACK_SIZE_SENSOR          256U    /* 传感器采集任务栈大小 (1KB) */
#define TASK_STACK_SIZE_ACTUATOR        256U    /* 执行器控制任务栈大小 (1KB) */
#define TASK_STACK_SIZE_CAN_COMM        512U    /* CAN通信任务栈大小 (2KB) - 通信缓冲需要更多栈空间 */
#define TASK_STACK_SIZE_LIN_COMM        256U    /* LIN通信任务栈大小 (1KB) */
#define TASK_STACK_SIZE_DIAGNOSTIC      512U    /* 诊断任务栈大小 (2KB) - 字符串处理需要更多栈空间 */
#define TASK_STACK_SIZE_HMI             512U    /* HMI任务栈大小 (2KB) - sprintf等函数需要更多栈空间 */

/* FreeRTOS任务周期配置 (ms) */
#define SAFETY_MONITOR_PERIOD_MS        10U     /* 安全监控任务周期 */
#define SENSOR_TASK_PERIOD_MS           100U    /* 传感器采集任务周期 */
#define ACTUATOR_TASK_PERIOD_MS         20U     /* 执行器控制任务周期 */
#define CAN_TASK_PERIOD_MS              10U     /* CAN通信任务周期 */
#define LIN_TASK_PERIOD_MS              20U     /* LIN通信任务周期 */
#define DIAGNOSTIC_TASK_PERIOD_MS       50U     /* 诊断任务周期 */
#define HMI_TASK_PERIOD_MS              100U    /* HMI任务周期 */

/* 硬件引脚配置，遵循品智科技例程标准 */
#define LED1_PORT                       PTD     /* LED1端口 */
#define LED1_PIN                        16U     /* LED1引脚 */
#define LED2_PORT                       PTD     /* LED2端口 */
#define LED2_PIN                        15U     /* LED2引脚 */
#define LED3_PORT                       PTD     /* LED3端口 */
#define LED3_PIN                        1U      /* LED3引脚 */
#define LED4_PORT                       PTD     /* LED4端口 */
#define LED4_PIN                        0U      /* LED4引脚 */

#define KEY1_PORT                       PTC     /* KEY1端口 */
#define KEY1_PIN                        12U     /* KEY1引脚 */
#define KEY2_PORT                       PTC     /* KEY2端口 */
#define KEY2_PIN                        13U     /* KEY2引脚 */
#define KEY3_PORT                       PTB     /* KEY3端口 */
#define KEY3_PIN                        2U      /* KEY3引脚 */

/* ADC配置 */
#define ADC_VREF_HIGH                   3.3f    /* ADC参考电压上限 */
#define ADC_VREF_LOW                    0.0f    /* ADC参考电压下限 */
#define ADC_RESOLUTION_BITS             12U     /* ADC分辨率 */
#define ADC_MAX_VALUE                   4095U   /* ADC最大值 */

/* CAN配置 */
#define CAN_BAUDRATE                    500000U /* CAN波特率 500kbps */
#define CAN_MSG_ID_BCM_STATUS           0x123U  /* BCM状态消息ID */
#define CAN_MSG_ID_SENSOR_DATA          0x124U  /* 传感器数据消息ID */
#define CAN_MSG_ID_ENGINE_STATUS        0x125U  /* 发动机状态消息ID */
#define CAN_MSG_ID_DIAG_REQ             0x7DFU  /* 诊断请求消息ID */
#define CAN_MSG_ID_DIAG_RESP            0x7E8U  /* 诊断响应消息ID */

/* LIN配置 */
#define LIN_BAUDRATE                    19200U  /* LIN波特率 19.2kbps */
#define LIN_FRAME_ID_WINDOW_CTRL        0x01U   /* 车窗控制帧ID */
#define LIN_FRAME_ID_DOOR_CTRL          0x02U   /* 车门控制帧ID */
#define LIN_FRAME_ID_LIGHT_CTRL         0x03U   /* 灯光控制帧ID */
#define LIN_FRAME_ID_SLEEP              0x3CU   /* 睡眠帧ID */

/* UART配置 */
#define UART_BAUDRATE                   115200U /* UART波特率 */

/* 错误代码定义 */
typedef enum {
    ERROR_NONE = 0U,                /* 无错误 */
    ERROR_SENSOR_COLLECTION_FAILED, /* 传感器采集失败 */
    ERROR_CAN_SEND_FAILED,          /* CAN发送失败 */
    ERROR_LIN_SEND_FAILED,          /* LIN发送失败 */
    ERROR_DIAGNOSTIC_FAILED,        /* 诊断失败 */
    ERROR_STACK_OVERFLOW,           /* 栈溢出 */
    ERROR_MALLOC_FAILED,            /* 内存分配失败 */
    ERROR_SAFETY_CHECK_FAILED       /* 安全检查失败 */
} ErrorCode_t;

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

#endif /* SYSTEM_CONFIG_H */

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/