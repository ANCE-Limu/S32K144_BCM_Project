/**
 * @file main.c
 * @brief S32K144车载BCM主程序
 * @details 基于AUTOSAR架构理念的车载BCM系统主程序，遵循品智科技例程标准
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.1.0
 */

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "Cpu.h"
#include "delay.h"
#include "uart.h"
#include "key.h"
#include "oled.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* Application Layer Includes */
#include "sensor_manager.h"
#include "actuator_controller.h"
#include "communication_manager.h"
#include "diagnostic_manager.h"
#include "safety_monitor.h"
#include "hmi_manager.h"

/* RTE Layer Includes */
#include "rte_interface.h"

/* Configuration Includes */
#include "system_config.h"

/* Generated Code Includes - 使用PE自动生成的配置 */
extern adc_converter_config_t adConv1_ConvConfig0;
extern adc_chan_config_t adConv1_ChnConfig0;
extern adc_chan_config_t adConv1_ChnConfig1;

/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/
volatile int exit_code = 0;

/* 定义RTOS启动函数宏，指向rtos_start函数 */
#define PEX_RTOS_START rtos_start

/* 系统状态变量 */
static uint32_t g_system_tick_counter = 0;

/* FreeRTOS任务句柄 */
static TaskHandle_t h_safety_monitor_task = NULL;
static TaskHandle_t h_sensor_task = NULL;
static TaskHandle_t h_actuator_task = NULL;
static TaskHandle_t h_can_comm_task = NULL;
static TaskHandle_t h_lin_comm_task = NULL;
static TaskHandle_t h_diagnostic_task = NULL;
static TaskHandle_t h_hmi_task = NULL;

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/
/* RTOS启动函数 */
void rtos_start(void);

/* FreeRTOS任务函数 */
void SafetyMonitorTask(void *pvParameters);
void SensorTask(void *pvParameters);
void ActuatorTask(void *pvParameters);
void CANCommTask(void *pvParameters);
void LINCommTask(void *pvParameters);
void DiagnosticTask(void *pvParameters);
void HMITask(void *pvParameters);

/* FreeRTOS钩子函数 */
void vApplicationIdleHook(void);
void vApplicationTickHook(void);
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);
void vApplicationMallocFailedHook(void);

/*==================================================================================================
*                                       MAIN FUNCTION
==================================================================================================*/

/**
 * @brief 主函数
 * @details 系统入口点，负责系统初始化和任务调度启动，遵循品智科技例程标准
 */
int main(void)
{
    /* Write your local variable definition here */
    int MCU_Freq;  // 用于存储MCU主频
    
    /*** Processor Expert内部初始化. DON'T REMOVE THIS CODE!!! ***/
    #ifdef PEX_RTOS_INIT
        PEX_RTOS_INIT();                   /* 通过宏定义初始化freeRTOS初始化文件 */
    #endif
    /*** End of Processor Expert internal initialization.                    ***/

    /* 初始化时钟管理器 */
    CLOCK_SYS_Init(g_clockManConfigsArr, CLOCK_MANAGER_CONFIG_CNT, g_clockManCallbacksArr, CLOCK_MANAGER_CALLBACK_CNT);
    CLOCK_SYS_UpdateConfiguration(0U, CLOCK_MANAGER_POLICY_AGREEMENT);
    
    /* 初始化延时函数，返回MCU主频 */
    MCU_Freq = delay_init();
    
    /* 初始化IO引脚 */
    PINS_DRV_Init(NUM_OF_CONFIGURED_PINS, g_pin_mux_InitConfigArr);
    
    /* 初始化I2C（用于OLED通信） */
    I2C_MasterInit(&i2c1_instance, &i2c1_MasterConfig0);
    
    /* 初始化UART */
    LPUART_DRV_Init(INST_LPUART1, &lpuart1_State, &lpuart1_InitConfig0);
    
    /* 初始化OLED */
    oled_init();
    OLED_TITLE((uint8_t*)"S32K144", (uint8_t*)"BCM_SYS");
    
    /* 通过UART打印系统初始化完成信息和MCU主频 */
    u1_printf("S32K144 BCM系统初始化完成,MCU工作频率为 %d Mhz \r\n", MCU_Freq);
    u1_printf("FreeRTOS版本: %s \r\n", tskKERNEL_VERSION_NUMBER);

    /*** Don't write any code pass this line, or it will be deleted during code generation. ***/
    /*** RTOS startup code. Macro PEX_RTOS_START is defined by the RTOS component. DON'T MODIFY THIS CODE!!! ***/
    #ifdef PEX_RTOS_START
        PEX_RTOS_START();                  /* 启动RTOS，调用rtos_start函数 */
    #endif
    /*** End of RTOS startup code.  ***/
    /*** Processor Expert end of main routine. DON'T MODIFY THIS CODE!!! ***/
    
    /* 以下代码在RTOS启动后不会执行，除非RTOS调度器退出 */
    for(;;) {
        if(exit_code != 0) {
            break;
        }
    }
    return exit_code;
    /*** Processor Expert end of main routine. DON'T WRITE CODE BELOW!!! ***/
} /*** End of main routine. DO NOT MODIFY THIS TEXT!!! ***/

/*==================================================================================================
*                                    RTOS STARTUP FUNCTION
==================================================================================================*/

/**
 * @brief RTOS启动函数
 * @details 该函数负责创建所有应用任务并启动FreeRTOS调度器
 */
void rtos_start(void)
{
    /* 创建安全监控任务 - 最高优先级 */
    xTaskCreate( (TaskFunction_t)       SafetyMonitorTask,           // 任务函数
                (char * )                "SafetyMonitor",            // 任务名称
                (configSTACK_DEPTH_TYPE) TASK_STACK_SIZE_SAFETY_MONITOR,  // 堆栈大小
                (void * )                NULL,                       // 任务参数
                (UBaseType_t)            TASK_PRIORITY_SAFETY_MONITOR, // 任务优先级
                (TaskHandle_t *)         &h_safety_monitor_task      // 任务句柄
              );

    /* 创建传感器采集任务 */
    xTaskCreate( (TaskFunction_t)       SensorTask,                  // 任务函数
                (char * )                "SensorTask",               // 任务名称
                (configSTACK_DEPTH_TYPE) TASK_STACK_SIZE_SENSOR,     // 堆栈大小
                (void * )                NULL,                       // 任务参数
                (UBaseType_t)            TASK_PRIORITY_SENSOR,       // 任务优先级
                (TaskHandle_t *)         &h_sensor_task              // 任务句柄
              );

    /* 创建执行器控制任务 */
    xTaskCreate( (TaskFunction_t)       ActuatorTask,                // 任务函数
                (char * )                "ActuatorTask",             // 任务名称
                (configSTACK_DEPTH_TYPE) TASK_STACK_SIZE_ACTUATOR,   // 堆栈大小
                (void * )                NULL,                       // 任务参数
                (UBaseType_t)            TASK_PRIORITY_ACTUATOR,     // 任务优先级
                (TaskHandle_t *)         &h_actuator_task            // 任务句柄
              );

    /* 创建CAN通信任务 */
    xTaskCreate( (TaskFunction_t)       CANCommTask,                 // 任务函数
                (char * )                "CANCommTask",              // 任务名称
                (configSTACK_DEPTH_TYPE) TASK_STACK_SIZE_CAN_COMM,   // 堆栈大小
                (void * )                NULL,                       // 任务参数
                (UBaseType_t)            TASK_PRIORITY_CAN_COMM,     // 任务优先级
                (TaskHandle_t *)         &h_can_comm_task            // 任务句柄
              );

    /* 创建LIN通信任务 */
    xTaskCreate( (TaskFunction_t)       LINCommTask,                 // 任务函数
                (char * )                "LINCommTask",              // 任务名称
                (configSTACK_DEPTH_TYPE) TASK_STACK_SIZE_LIN_COMM,   // 堆栈大小
                (void * )                NULL,                       // 任务参数
                (UBaseType_t)            TASK_PRIORITY_LIN_COMM,     // 任务优先级
                (TaskHandle_t *)         &h_lin_comm_task            // 任务句柄
              );

    /* 创建诊断任务 */
    xTaskCreate( (TaskFunction_t)       DiagnosticTask,              // 任务函数
                (char * )                "DiagnosticTask",           // 任务名称
                (configSTACK_DEPTH_TYPE) TASK_STACK_SIZE_DIAGNOSTIC, // 堆栈大小
                (void * )                NULL,                       // 任务参数
                (UBaseType_t)            TASK_PRIORITY_DIAGNOSTIC,   // 任务优先级
                (TaskHandle_t *)         &h_diagnostic_task          // 任务句柄
              );

    /* 创建HMI任务 */
    xTaskCreate( (TaskFunction_t)       HMITask,                     // 任务函数
                (char * )                "HMITask",                  // 任务名称
                (configSTACK_DEPTH_TYPE) TASK_STACK_SIZE_HMI,        // 堆栈大小
                (void * )                NULL,                       // 任务参数
                (UBaseType_t)            TASK_PRIORITY_HMI,          // 任务优先级
                (TaskHandle_t *)         &h_hmi_task                 // 任务句柄
              );

    /* 启动FreeRTOS任务调度器，从此开始多任务执行 */
    vTaskStartScheduler();
}



/*==================================================================================================
*                                    FREERTOS TASK FUNCTIONS
==================================================================================================*/

/**
 * @brief 安全监控任务
 * @details 最高优先级任务，负责系统安全监控
 */
void SafetyMonitorTask(void *pvParameters)
{
    (void)pvParameters;  // 未使用的参数，防止编译警告
    
    /* 初始化安全监控模块 */
    Safety_Init();
    
    u1_printf("Safety Monitor Task Started\r\n");
    
    /* 任务主循环 */
    while (1) {
        /* 执行安全监控 */
        Safety_MonitorTask();
        
        /* 看门狗喂狗 */
        // WDOG_DRV_Trigger(INST_WATCHDOG1);  // 如果配置了看门狗
        
        /* 更新系统计数器 */
        g_system_tick_counter++;
        
        /* 任务延时，释放CPU给其他任务 */
        vTaskDelay(pdMS_TO_TICKS(SAFETY_MONITOR_PERIOD_MS));
    }
}

/**
 * @brief 传感器采集任务
 * @details 负责传感器数据采集和处理
 */
void SensorTask(void *pvParameters)
{
    (void)pvParameters;  // 未使用的参数，防止编译警告
    SensorData_t sensor_data;
    
    /* 初始化传感器管理模块 */
    Sensor_Init();
    
    u1_printf("Sensor Task Started\r\n");
    
    /* 任务主循环 */
    while (1) {
        /* 采集传感器数据 */
        if (Sensor_CollectData(&sensor_data) == E_OK) {
            /* 通过RTE接口写入传感器数据 */
            Rte_Write_SensorData(&sensor_data);
        } else {
            /* 传感器采集失败，报告错误 */
            // Safety_ReportError(ERROR_SENSOR_COLLECTION_FAILED);
        }
        
        /* 任务延时 */
        vTaskDelay(pdMS_TO_TICKS(SENSOR_TASK_PERIOD_MS));
    }
}

/**
 * @brief 执行器控制任务
 * @details 负责车身执行器控制
 */
void ActuatorTask(void *pvParameters)
{
    (void)pvParameters;  // 未使用的参数，防止编译警告
    SensorData_t sensor_data;
    uint8_t pinstate;
    
    /* 初始化执行器控制模块 */
    Actuator_Init();
    
    u1_printf("Actuator Task Started\r\n");
    
    /* 任务主循环 */
    while (1) {
        /* 处理按键输入 */
        pinstate = KEY_Proc(1);  // 使用品智科技的按键处理函数
        if (pinstate != 0) {
            Actuator_ProcessKeyInput(pinstate);
        }
        
        /* 从RTE接口读取传感器数据 */
        if (Rte_Read_SensorData(&sensor_data) == E_OK) {
            /* 执行器控制逻辑 */
            Actuator_ProcessSensorData(&sensor_data);
        }
        
        /* 执行器主函数 */
        Actuator_MainFunction();
        
        /* 任务延时 */
        vTaskDelay(pdMS_TO_TICKS(ACTUATOR_TASK_PERIOD_MS));
    }
}

/**
 * @brief CAN通信任务
 * @details 负责CAN总线通信
 */
void CANCommTask(void *pvParameters)
{
    (void)pvParameters;  // 未使用的参数，防止编译警告
    
    /* 初始化CAN通信模块 */
    CAN_Init();
    
    u1_printf("CAN Communication Task Started\r\n");
    
    /* 任务主循环 */
    while (1) {
        /* CAN通信主函数 */
        CAN_MainFunction();
        
        /* 任务延时 */
        vTaskDelay(pdMS_TO_TICKS(CAN_TASK_PERIOD_MS));
    }
}

/**
 * @brief LIN通信任务
 * @details 负责LIN总线通信
 */
void LINCommTask(void *pvParameters)
{
    (void)pvParameters;  // 未使用的参数，防止编译警告
    
    /* 初始化LIN通信模块 */
    LIN_Init();
    
    u1_printf("LIN Communication Task Started\r\n");
    
    /* 任务主循环 */
    while (1) {
        /* LIN通信主函数 */
        LIN_MainFunction();
        
        /* 处理LIN调度表 */
        LIN_ProcessScheduleTable();
        
        /* 任务延时 */
        vTaskDelay(pdMS_TO_TICKS(LIN_TASK_PERIOD_MS));
    }
}

/**
 * @brief 诊断任务
 * @details 负责UDS诊断服务
 */
void DiagnosticTask(void *pvParameters)
{
    (void)pvParameters;  // 未使用的参数，防止编译警告
    
    /* 初始化诊断模块 */
    Diagnostic_Init();
    
    u1_printf("Diagnostic Task Started\r\n");
    
    /* 任务主循环 */
    while (1) {
        /* 诊断主函数 */
        Diagnostic_MainFunction();
        
        /* 处理心跳消息 */
        Diagnostic_ProcessTesterPresent();
        
        /* 任务延时 */
        vTaskDelay(pdMS_TO_TICKS(DIAGNOSTIC_TASK_PERIOD_MS));
    }
}

/**
 * @brief HMI任务
 * @details 负责人机界面显示
 */
void HMITask(void *pvParameters)
{
    (void)pvParameters;  // 未使用的参数，防止编译警告
    
    /* 初始化HMI模块 */
    HMI_Init();
    
    u1_printf("HMI Task Started\r\n");
    
    /* 任务主循环 */
    while (1) {
        /* 更新显示 */
        HMI_UpdateDisplay();
        
        /* 处理LED指示 */
        HMI_ProcessLEDIndication();
        
        /* HMI主函数 */
        HMI_MainFunction();
        
        /* 任务延时 */
        vTaskDelay(pdMS_TO_TICKS(HMI_TASK_PERIOD_MS));
    }
}

/*==================================================================================================
*                                    FREERTOS HOOK FUNCTIONS
==================================================================================================*/

/**
 * @brief 空闲任务钩子函数
 * @details 在空闲任务中执行低优先级操作
 */
void vApplicationIdleHook(void)
{
    /* 进入低功耗模式 */
    __WFI();
}

/**
 * @brief 时钟节拍钩子函数
 * @details 在每个时钟节拍中执行
 */
void vApplicationTickHook(void)
{
    /* 更新系统时间戳 */
    g_system_tick_counter++;
}

/**
 * @brief 栈溢出钩子函数
 * @details 检测到栈溢出时调用
 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    
    /* 记录栈溢出错误 */
    Safety_ReportError(ERROR_STACK_OVERFLOW);
    
    /* 输出错误信息 */
    u1_printf("Stack Overflow in Task: %s\r\n", pcTaskName);
    
    /* 进入错误处理 - 简单的LED闪烁指示 */
    while (1) {
        PINS_DRV_TogglePins(PTD, 1 << 16);  // LED1闪烁
        delay_ms(100);
    }
}

/**
 * @brief 内存分配失败钩子函数
 * @details 内存分配失败时调用
 */
void vApplicationMallocFailedHook(void)
{
    /* 记录内存分配失败错误 */
    Safety_ReportError(ERROR_MALLOC_FAILED);
    
    /* 输出错误信息 */
    u1_printf("Memory Allocation Failed\r\n");
    
    /* 进入错误处理 - 简单的LED闪烁指示 */
    while (1) {
        PINS_DRV_TogglePins(PTD, 1 << 15);  // LED2闪烁
        delay_ms(200);
    }
}



/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/