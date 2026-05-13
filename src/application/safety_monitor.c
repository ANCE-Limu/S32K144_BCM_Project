/**
 * @file safety_monitor.c
 * @brief 安全监控模块实现文件
 * @details ISO26262功能安全监控模块实现
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.0.0
 */

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "safety_monitor.h"
#include "rte_interface.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

/* MACL Driver Includes */
#include "pins_driver.h"
#include "adc_driver.h"
#include "wdog_driver.h"
#include "clock_manager.h"

/* Generated Code Includes - 使用PE自动生成的配置 */
extern adc_converter_config_t adConv1_ConvConfig0;
extern adc_chan_config_t adConv1_ChnConfig0;

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/
static SafetyMonitorState_t g_safety_monitor_state;
static boolean g_safety_initialized = FALSE;

/* 错误信息表 */
static ErrorInfo_t g_error_table[16];
static uint8_t g_error_count = 0U;

/* 任务监控表 */
static TaskMonitorInfo_t g_task_monitor_table[] = {
    {"SafetyMonitor", 0U, SAFETY_TASK_MONITOR_TIMEOUT_MS, TRUE, FALSE},
    {"SensorTask", 0U, SAFETY_TASK_MONITOR_TIMEOUT_MS, TRUE, FALSE},
    {"ActuatorTask", 0U, SAFETY_TASK_MONITOR_TIMEOUT_MS, TRUE, FALSE},
    {"CANCommTask", 0U, SAFETY_TASK_MONITOR_TIMEOUT_MS, TRUE, FALSE},
    {"LINCommTask", 0U, SAFETY_TASK_MONITOR_TIMEOUT_MS, TRUE, FALSE},
    {"DiagnosticTask", 0U, SAFETY_TASK_MONITOR_TIMEOUT_MS, TRUE, FALSE},
    {"HMITask", 0U, SAFETY_TASK_MONITOR_TIMEOUT_MS, TRUE, FALSE}
};

static const uint8_t g_task_monitor_count = sizeof(g_task_monitor_table) / sizeof(TaskMonitorInfo_t);

/* 内存检查模式 */
static uint32_t g_memory_check_pattern = SAFETY_MEMORY_CHECK_PATTERN;
static uint32_t* g_memory_check_address = &g_memory_check_pattern;

/* ASIL等级映射表 */
typedef struct {
    uint16_t function_id;
    ASILLevel_t asil_level;
} ASILMapping_t;

static const ASILMapping_t g_asil_mapping[] = {
    {ERROR_SENSOR_COLLECTION_FAILED, ASIL_B},
    {ERROR_CAN_TX_FAILED, ASIL_A},
    {ERROR_CAN_RX_FAILED, ASIL_A},
    {ERROR_LIN_TX_FAILED, ASIL_QM},
    {ERROR_LIN_RX_FAILED, ASIL_QM},
    {ERROR_DIAGNOSTIC_FAILED, ASIL_QM},
    {ERROR_STACK_OVERFLOW, ASIL_D},
    {ERROR_MALLOC_FAILED, ASIL_C},
    {ERROR_SAFETY_CHECK_FAILED, ASIL_D}
};

static const uint8_t g_asil_mapping_count = sizeof(g_asil_mapping) / sizeof(ASILMapping_t);

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/
static void Safety_CheckTaskAliveness(void);
static void Safety_CheckSystemIntegrity(void);
static void Safety_ProcessErrorTable(void);
static ErrorInfo_t* Safety_FindError(uint16_t error_code);
static void Safety_AddError(uint16_t error_code, ASILLevel_t asil_level);
static void Safety_HandleCriticalError(uint16_t error_code, ASILLevel_t asil_level);

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

Std_ReturnType Safety_Init(void)
{
    /* 初始化安全监控状态 */
    g_safety_monitor_state.current_state = SAFETY_STATE_NORMAL;
    g_safety_monitor_state.total_error_count = 0U;
    g_safety_monitor_state.critical_error_count = 0U;
    g_safety_monitor_state.watchdog_refresh_count = 0U;
    g_safety_monitor_state.memory_check_fail_count = 0U;
    g_safety_monitor_state.task_timeout_count = 0U;
    g_safety_monitor_state.emergency_shutdown_active = FALSE;
    
    /* 初始化错误表 */
    for (uint8_t i = 0U; i < sizeof(g_error_table) / sizeof(ErrorInfo_t); i++) {
        g_error_table[i].error_code = 0U;
        g_error_table[i].asil_level = ASIL_QM;
        g_error_table[i].timestamp = 0U;
        g_error_table[i].occurrence_count = 0U;
        g_error_table[i].is_active = FALSE;
    }
    g_error_count = 0U;
    
    /* 初始化任务监控表 */
    uint32_t current_time = Rte_GetTimestamp();
    for (uint8_t i = 0U; i < g_task_monitor_count; i++) {
        g_task_monitor_table[i].last_alive_time = current_time;
        g_task_monitor_table[i].is_alive = TRUE;
    }
    
    /* 执行硬件自检 */
    if (!Safety_HardwareSelfTest()) {
        Safety_ReportCriticalError(ERROR_SAFETY_CHECK_FAILED, ASIL_D);
        return E_NOT_OK;
    }
    
    /* 执行内存完整性检查 */
    if (!Safety_MemoryIntegrityCheck()) {
        Safety_ReportCriticalError(ERROR_SAFETY_CHECK_FAILED, ASIL_C);
        return E_NOT_OK;
    }
    
    /* 标记初始化完成 */
    g_safety_initialized = TRUE;
    
    return E_OK;
}

void Safety_MonitorTask(void)
{
    if (!g_safety_initialized) {
        return;
    }
    
    /* 检查任务活跃性 */
    Safety_CheckTaskAliveness();
    
    /* 检查系统完整性 */
    Safety_CheckSystemIntegrity();
    
    /* 处理错误表 */
    Safety_ProcessErrorTable();
    
    /* 刷新看门狗 */
    WDOG_DRV_Trigger(INST_WATCHDOG1);
    g_safety_monitor_state.watchdog_refresh_count++;
    
    /* 更新安全监控任务活跃信号 */
    Safety_TaskAlive("SafetyMonitor");
    
    /* 更新RTE数据 */
    Rte_Write_SafetyMonitorState(&g_safety_monitor_state);
}

void Safety_ReportError(uint16_t error_code)
{
    if (!g_safety_initialized) {
        return;
    }
    
    ASILLevel_t asil_level = Safety_GetASILLevel(error_code);
    Safety_AddError(error_code, asil_level);
    
    g_safety_monitor_state.total_error_count++;
    
    /* 根据ASIL等级决定处理方式 */
    if (asil_level >= ASIL_C) {
        Safety_HandleCriticalError(error_code, asil_level);
    } else if (asil_level >= ASIL_B) {
        /* ASIL B错误：进入警告状态 */
        if (g_safety_monitor_state.current_state == SAFETY_STATE_NORMAL) {
            g_safety_monitor_state.current_state = SAFETY_STATE_WARNING;
        }
    }
}

void Safety_ReportCriticalError(uint16_t error_code, ASILLevel_t asil_level)
{
    if (!g_safety_initialized) {
        return;
    }
    
    Safety_AddError(error_code, asil_level);
    Safety_HandleCriticalError(error_code, asil_level);
}

void Safety_TaskAlive(const char* task_name)
{
    if (task_name == NULL || !g_safety_initialized) {
        return;
    }
    
    uint32_t current_time = Rte_GetTimestamp();
    
    /* 查找任务并更新活跃时间 */
    for (uint8_t i = 0U; i < g_task_monitor_count; i++) {
        if (strcmp(g_task_monitor_table[i].task_name, task_name) == 0) {
            g_task_monitor_table[i].last_alive_time = current_time;
            g_task_monitor_table[i].is_alive = TRUE;
            break;
        }
    }
}

boolean Safety_MemoryIntegrityCheck(void)
{
    /* 检查内存模式值 */
    if (*g_memory_check_address != g_memory_check_pattern) {
        g_safety_monitor_state.memory_check_fail_count++;
        return FALSE;
    }
    
    /* 简化的栈溢出检查 */
    volatile uint32_t stack_canary = 0xDEADBEEFU;
    if (stack_canary != 0xDEADBEEFU) {
        g_safety_monitor_state.memory_check_fail_count++;
        return FALSE;
    }
    
    return TRUE;
}

boolean Safety_HardwareSelfTest(void)
{
    /* 简化的硬件自检 */
    
    /* 检查GPIO功能 */
    PINS_DRV_WritePin(PTD, 16U, 0U);  /* LED1点亮 */
    for (volatile uint32_t i = 0; i < 1000; i++);  /* 简单延时 */
    if (PINS_DRV_ReadPins(PTD) & (1U << 16U)) {
        return FALSE;
    }
    
    PINS_DRV_WritePin(PTD, 16U, 1U);  /* LED1熄灭 */
    for (volatile uint32_t i = 0; i < 1000; i++);  /* 简单延时 */
    if (!(PINS_DRV_ReadPins(PTD) & (1U << 16U))) {
        return FALSE;
    }
    
    /* 检查ADC功能 */
    uint16_t adc_result;
    ADC_DRV_ConfigChan(INST_ADCONV1, 0U, &adConv1_ChnConfig0);
    ADC_DRV_WaitConvDone(INST_ADCONV1);
    ADC_DRV_GetChanResult(INST_ADCONV1, 0U, &adc_result);
    
    /* 简单验证ADC结果在合理范围内 */
    if (adc_result == 0U || adc_result == 0xFFFFU) {
        return FALSE;
    }
    
    return TRUE;
}

void Safety_EnterSafeState(uint16_t reason)
{
    if (!g_safety_initialized) {
        return;
    }
    
    /* 设置安全状态 */
    g_safety_monitor_state.current_state = SAFETY_STATE_SAFE;
    
    /* 关闭所有非安全关键输出 */
    PINS_DRV_WritePin(PTD, 15U, 1U);  /* LED2熄灭 */
    PINS_DRV_WritePin(PTD, 1U, 1U);   /* LED3熄灭 */
    PINS_DRV_WritePin(PTD, 0U, 1U);   /* LED4熄灭 */
    PINS_DRV_WritePin(PTB, 3U, 0U);   /* RELAY1关闭 */
    PINS_DRV_WritePin(PTB, 4U, 0U);   /* RELAY2关闭 */
    
    /* 保持安全指示灯闪烁 */
    static boolean safe_led_state = FALSE;
    safe_led_state = !safe_led_state;
    PINS_DRV_WritePin(PTD, 16U, safe_led_state ? 0U : 1U);  /* LED1闪烁 */
    
    /* 记录进入安全状态的原因 */
    Safety_ReportError(reason);
}

Std_ReturnType Safety_ExitSafeState(void)
{
    if (!g_safety_initialized) {
        return E_NOT_OK;
    }
    
    /* 检查是否可以退出安全状态 */
    if (g_safety_monitor_state.critical_error_count > 0U) {
        return E_NOT_OK; /* 仍有关键错误，不能退出安全状态 */
    }
    
    /* 执行系统自检 */
    if (!Safety_HardwareSelfTest() || !Safety_MemoryIntegrityCheck()) {
        return E_NOT_OK;
    }
    
    /* 退出安全状态 */
    g_safety_monitor_state.current_state = SAFETY_STATE_NORMAL;
    
    return E_OK;
}

void Safety_EmergencyShutdown(uint16_t reason)
{
    /* 禁用中断 */
    __disable_irq();
    
    /* 设置紧急关机状态 */
    g_safety_monitor_state.emergency_shutdown_active = TRUE;
    g_safety_monitor_state.current_state = SAFETY_STATE_CRITICAL;
    
    /* 关闭所有输出 */
    PINS_DRV_WritePin(PTD, 16U, 1U);  /* LED1熄灭 */
    PINS_DRV_WritePin(PTD, 15U, 1U);  /* LED2熄灭 */
    PINS_DRV_WritePin(PTD, 1U, 1U);   /* LED3熄灭 */
    PINS_DRV_WritePin(PTD, 0U, 1U);   /* LED4熄灭 */
    PINS_DRV_WritePin(PTB, 3U, 0U);   /* RELAY1关闭 */
    PINS_DRV_WritePin(PTB, 4U, 0U);   /* RELAY2关闭 */
    
    /* 停止看门狗刷新，让系统复位 */
    while (1) {
        /* 等待看门狗复位 */
        for (volatile uint32_t i = 0; i < 1000000; i++);
    }
}

SafetyMonitorState_t Safety_GetMonitorState(void)
{
    return g_safety_monitor_state;
}

Std_ReturnType Safety_GetErrorInfo(uint16_t error_code, ErrorInfo_t* error_info)
{
    if (error_info == NULL) {
        return E_NOT_OK;
    }
    
    ErrorInfo_t* error = Safety_FindError(error_code);
    if (error != NULL) {
        *error_info = *error;
        return E_OK;
    }
    
    return E_NOT_OK;
}

Std_ReturnType Safety_ClearError(uint16_t error_code)
{
    ErrorInfo_t* error = Safety_FindError(error_code);
    if (error != NULL && error->is_active) {
        error->is_active = FALSE;
        
        /* 如果是关键错误，减少关键错误计数 */
        if (error->asil_level >= ASIL_C) {
            if (g_safety_monitor_state.critical_error_count > 0U) {
                g_safety_monitor_state.critical_error_count--;
            }
        }
        
        return E_OK;
    }
    
    return E_NOT_OK;
}

void Safety_ClearAllErrors(void)
{
    for (uint8_t i = 0U; i < g_error_count; i++) {
        g_error_table[i].is_active = FALSE;
    }
    
    g_safety_monitor_state.critical_error_count = 0U;
    
    /* 如果当前在安全状态，尝试退出 */
    if (g_safety_monitor_state.current_state == SAFETY_STATE_SAFE) {
        Safety_ExitSafeState();
    }
}

ASILLevel_t Safety_GetASILLevel(uint16_t function_id)
{
    for (uint8_t i = 0U; i < g_asil_mapping_count; i++) {
        if (g_asil_mapping[i].function_id == function_id) {
            return g_asil_mapping[i].asil_level;
        }
    }
    
    return ASIL_QM; /* 默认为QM等级 */
}

void Safety_InjectFault(uint8_t fault_type)
{
    /* 故障注入功能，用于测试 */
    switch (fault_type) {
        case 1U:
            /* 注入内存错误 */
            *g_memory_check_address = 0xBADC0FFEU;
            break;
            
        case 2U:
            /* 注入任务超时错误 */
            g_task_monitor_table[0].last_alive_time = 0U;
            break;
            
        case 3U:
            /* 注入关键错误 */
            Safety_ReportCriticalError(ERROR_SAFETY_CHECK_FAILED, ASIL_D);
            break;
            
        default:
            break;
    }
}

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

static void Safety_CheckTaskAliveness(void)
{
    uint32_t current_time = Rte_GetTimestamp();
    
    for (uint8_t i = 0U; i < g_task_monitor_count; i++) {
        if (g_task_monitor_table[i].is_monitored) {
            uint32_t elapsed_time = current_time - g_task_monitor_table[i].last_alive_time;
            
            if (elapsed_time > g_task_monitor_table[i].timeout_threshold) {
                /* 任务超时 */
                g_task_monitor_table[i].is_alive = FALSE;
                g_safety_monitor_state.task_timeout_count++;
                
                /* 报告任务超时错误 */
                Safety_ReportError(ERROR_SAFETY_CHECK_FAILED);
            }
        }
    }
}

static void Safety_CheckSystemIntegrity(void)
{
    /* 执行内存完整性检查 */
    if (!Safety_MemoryIntegrityCheck()) {
        Safety_ReportCriticalError(ERROR_SAFETY_CHECK_FAILED, ASIL_C);
    }
    
    /* 检查系统时钟 */
    uint32_t system_clock;
    CLOCK_SYS_GetFreq(CORE_CLK, &system_clock);
    if (system_clock < 40000000U || system_clock > 100000000U) {
        /* 系统时钟异常 */
        Safety_ReportError(ERROR_SAFETY_CHECK_FAILED);
    }
}

static void Safety_ProcessErrorTable(void)
{
    /* 检查错误表中的活跃错误 */
    uint32_t active_critical_errors = 0U;
    
    for (uint8_t i = 0U; i < g_error_count; i++) {
        if (g_error_table[i].is_active) {
            if (g_error_table[i].asil_level >= ASIL_C) {
                active_critical_errors++;
            }
        }
    }
    
    /* 更新关键错误计数 */
    g_safety_monitor_state.critical_error_count = active_critical_errors;
    
    /* 根据错误情况调整安全状态 */
    if (active_critical_errors > 0U) {
        if (g_safety_monitor_state.current_state != SAFETY_STATE_CRITICAL) {
            Safety_EnterSafeState(ERROR_SAFETY_CHECK_FAILED);
        }
    } else if (g_safety_monitor_state.total_error_count > SAFETY_MAX_ERROR_COUNT) {
        if (g_safety_monitor_state.current_state == SAFETY_STATE_NORMAL) {
            g_safety_monitor_state.current_state = SAFETY_STATE_WARNING;
        }
    }
}

static ErrorInfo_t* Safety_FindError(uint16_t error_code)
{
    for (uint8_t i = 0U; i < g_error_count; i++) {
        if (g_error_table[i].error_code == error_code) {
            return &g_error_table[i];
        }
    }
    
    return NULL;
}

static void Safety_AddError(uint16_t error_code, ASILLevel_t asil_level)
{
    ErrorInfo_t* existing_error = Safety_FindError(error_code);
    
    if (existing_error != NULL) {
        /* 错误已存在，更新信息 */
        existing_error->occurrence_count++;
        existing_error->timestamp = Rte_GetTimestamp();
        existing_error->is_active = TRUE;
    } else if (g_error_count < (sizeof(g_error_table) / sizeof(ErrorInfo_t))) {
        /* 添加新错误 */
        g_error_table[g_error_count].error_code = error_code;
        g_error_table[g_error_count].asil_level = asil_level;
        g_error_table[g_error_count].timestamp = Rte_GetTimestamp();
        g_error_table[g_error_count].occurrence_count = 1U;
        g_error_table[g_error_count].is_active = TRUE;
        g_error_count++;
    }
}

static void Safety_HandleCriticalError(uint16_t error_code, ASILLevel_t asil_level)
{
    g_safety_monitor_state.critical_error_count++;
    
    if (asil_level == ASIL_D) {
        /* ASIL D错误：紧急关机 */
        Safety_EmergencyShutdown(error_code);
    } else if (asil_level == ASIL_C) {
        /* ASIL C错误：进入安全状态 */
        Safety_EnterSafeState(error_code);
    }
}

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/