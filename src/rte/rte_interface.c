/**
 * @file rte_interface.c
 * @brief RTE接口实现文件
 * @details 运行时环境接口实现，提供组件间通信
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 2.0.0
 */

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "rte_interface.h"
#include "actuator_controller.h"
#include "diagnostic_manager.h"
#include "safety_monitor.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/
static boolean g_rte_initialized = FALSE;

/* 数据缓冲区 */
static SensorData_t g_sensor_data_buffer;
static ActuatorState_t g_actuator_state_buffer;
static DiagnosticMessage_t g_diagnostic_message_buffer;
static DiagnosticState_t g_diagnostic_state_buffer;
static SafetyMonitorState_t g_safety_monitor_state_buffer;

/* 数据有效性标志 */
static boolean g_sensor_data_valid = FALSE;
static boolean g_actuator_state_valid = FALSE;
static boolean g_diagnostic_message_valid = FALSE;
static boolean g_diagnostic_state_valid = FALSE;
static boolean g_safety_monitor_state_valid = FALSE;

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

Std_ReturnType Rte_Init(void)
{
    /* 初始化数据缓冲区 */
    memset(&g_sensor_data_buffer, 0, sizeof(SensorData_t));
    memset(&g_actuator_state_buffer, 0, sizeof(ActuatorState_t));
    memset(&g_diagnostic_message_buffer, 0, sizeof(DiagnosticMessage_t));
    memset(&g_diagnostic_state_buffer, 0, sizeof(DiagnosticState_t));
    memset(&g_safety_monitor_state_buffer, 0, sizeof(SafetyMonitorState_t));
    
    /* 重置数据有效性标志 */
    g_sensor_data_valid = FALSE;
    g_actuator_state_valid = FALSE;
    g_diagnostic_message_valid = FALSE;
    g_diagnostic_state_valid = FALSE;
    g_safety_monitor_state_valid = FALSE;
    
    /* 标记初始化完成 */
    g_rte_initialized = TRUE;
    
    return E_OK;
}

/*==================================================================================================
*                                    传感器数据接口
==================================================================================================*/

Std_ReturnType Rte_Write_SensorData(const SensorData_t* data)
{
    if (data == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据，不使用互斥量 */
    g_sensor_data_buffer = *data;
    g_sensor_data_valid = TRUE;
    
    return E_OK;
}

Std_ReturnType Rte_Read_SensorData(SensorData_t* data)
{
    if (data == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据，不使用互斥量 */
    if (g_sensor_data_valid) {
        *data = g_sensor_data_buffer;
        return E_OK;
    }
    
    return E_NOT_OK;
}

/*==================================================================================================
*                                    执行器状态接口
==================================================================================================*/

Std_ReturnType Rte_Write_ActuatorState(const ActuatorState_t* state)
{
    if (state == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据，不使用互斥量 */
    g_actuator_state_buffer = *state;
    g_actuator_state_valid = TRUE;
    
    return E_OK;
}

Std_ReturnType Rte_Read_ActuatorState(ActuatorState_t* state)
{
    if (state == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据，不使用互斥量 */
    if (g_actuator_state_valid) {
        *state = g_actuator_state_buffer;
        return E_OK;
    }
    
    return E_NOT_OK;
}

/*==================================================================================================
*                                    诊断消息接口
==================================================================================================*/

Std_ReturnType Rte_Write_DiagnosticMessage(const DiagnosticMessage_t* message)
{
    if (message == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据，不使用互斥量 */
    g_diagnostic_message_buffer = *message;
    g_diagnostic_message_valid = TRUE;
    
    return E_OK;
}

Std_ReturnType Rte_Read_DiagnosticMessage(DiagnosticMessage_t* message)
{
    if (message == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据，不使用互斥量 */
    if (g_diagnostic_message_valid) {
        *message = g_diagnostic_message_buffer;
        g_diagnostic_message_valid = FALSE; /* 消息读取后清除有效性 */
        return E_OK;
    }
    
    return E_NOT_OK;
}

/*==================================================================================================
*                                    RTE调用接口
==================================================================================================*/

Std_ReturnType Rte_Call_SetHeadlight(LightState_t state)
{
    /* 调用执行器控制模块的接口 */
    return Actuator_SetHeadlight(state);
}

Std_ReturnType Rte_Call_SetTurnSignal(TurnSignalState_t state)
{
    /* 调用执行器控制模块的接口 */
    return Actuator_SetTurnSignal(state);
}

Std_ReturnType Rte_Call_SetWindowPosition(uint8_t position)
{
    /* 调用执行器控制模块的接口 */
    return Actuator_SetWindowPosition(position);
}

Std_ReturnType Rte_Call_SetDoorLock(boolean state)
{
    /* 调用执行器控制模块的接口 */
    return Actuator_SetDoorLock(state);
}

/*==================================================================================================
*                                    诊断状态接口实现
==================================================================================================*/

Std_ReturnType Rte_Write_DiagnosticState(const DiagnosticState_t* state)
{
    if (state == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据 */
    g_diagnostic_state_buffer = *state;
    g_diagnostic_state_valid = TRUE;
    
    return E_OK;
}

Std_ReturnType Rte_Read_DiagnosticState(DiagnosticState_t* state)
{
    if (state == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据 */
    if (g_diagnostic_state_valid) {
        *state = g_diagnostic_state_buffer;
        return E_OK;
    }
    
    return E_NOT_OK;
}

/*==================================================================================================
*                                    安全监控状态接口实现
==================================================================================================*/

Std_ReturnType Rte_Write_SafetyMonitorState(const SafetyMonitorState_t* state)
{
    if (state == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据 */
    g_safety_monitor_state_buffer = *state;
    g_safety_monitor_state_valid = TRUE;
    
    return E_OK;
}

Std_ReturnType Rte_Read_SafetyMonitorState(SafetyMonitorState_t* state)
{
    if (state == NULL || !g_rte_initialized) {
        return E_NOT_OK;
    }
    
    /* 简化实现，直接复制数据 */
    if (g_safety_monitor_state_valid) {
        *state = g_safety_monitor_state_buffer;
        return E_OK;
    }
    
    return E_NOT_OK;
}

/*==================================================================================================
*                                    时间戳接口实现
==================================================================================================*/

uint32_t Rte_GetTimestamp(void)
{
    /* 使用FreeRTOS的tick计数作为时间戳，转换为毫秒 */
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/