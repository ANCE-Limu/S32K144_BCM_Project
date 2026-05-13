/**
 * @file hmi_manager.c
 * @brief HMI管理模块实现文件
 * @details 人机界面管理模块实现
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.0.0
 */

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "hmi_manager.h"
#include "rte_interface.h"
#include "sensor_manager.h"
#include "actuator_controller.h"
#include "safety_monitor.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <string.h>

/* MACL Driver Includes */
#include "lpuart_driver.h"
#include "clock_manager.h"

/* Generated Code Includes - 使用PE自动生成的配置 */
extern lpuart_state_t lpuart1_State;

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/
static boolean g_hmi_initialized = FALSE;
static uint32_t g_display_update_counter = 0U;

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/
static void HMI_DisplaySystemStatus(void);
static void HMI_DisplaySensorData(void);
static void HMI_DisplayActuatorStatus(void);
static void HMI_DisplaySafetyStatus(void);

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

Std_ReturnType HMI_Init(void)
{
    /* HMI初始化 - OLED显示器初始化在BSW层完成 */
    
    /* 显示启动信息 */
    char buffer[128];
    sprintf(buffer, "=== S32K144 BCM System ===\r\n");
    LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    sprintf(buffer, "Version: V1.0.0\r\n");
    LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    sprintf(buffer, "Build Date: %s %s\r\n", __DATE__, __TIME__);
    LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    sprintf(buffer, "==========================\r\n");
    LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    
    /* 重置显示计数器 */
    g_display_update_counter = 0U;
    
    /* 标记初始化完成 */
    g_hmi_initialized = TRUE;
    
    return E_OK;
}

void HMI_MainFunction(void)
{
    if (!g_hmi_initialized) {
        return;
    }
    
    /* 周期性显示系统信息 */
    g_display_update_counter++;
    
    if (g_display_update_counter >= 50U) { /* 每5秒显示一次 */
        g_display_update_counter = 0U;
        HMI_DisplaySystemStatus();
    }
}

void HMI_UpdateDisplay(void)
{
    if (!g_hmi_initialized) {
        return;
    }
    
    /* 简化的显示更新 - 通过UART输出状态信息 */
    static uint32_t display_cycle = 0U;
    display_cycle++;
    
    switch (display_cycle % 4U) {
        case 0U:
            HMI_DisplaySensorData();
            break;
        case 1U:
            HMI_DisplayActuatorStatus();
            break;
        case 2U:
            HMI_DisplaySafetyStatus();
            break;
        case 3U:
            /* 显示通信状态等其他信息 */
            break;
        default:
            break;
    }
}

void HMI_ProcessLEDIndication(void)
{
    if (!g_hmi_initialized) {
        return;
    }
    
    /* LED指示逻辑在actuator_controller中处理 */
    /* 这里可以添加额外的HMI相关LED控制 */
    
    SafetyMonitorState_t safety_state;
    if (Rte_Read_SafetyMonitorState(&safety_state) == E_OK) {
        /* 根据安全状态控制系统状态LED */
        switch (safety_state.current_state) {
            case SAFETY_STATE_NORMAL:
                /* 正常状态：LED1常亮 */
                break;
            case SAFETY_STATE_WARNING:
                /* 警告状态：LED1慢闪 */
                break;
            case SAFETY_STATE_ERROR:
            case SAFETY_STATE_SAFE:
                /* 错误/安全状态：LED1快闪 */
                break;
            case SAFETY_STATE_CRITICAL:
                /* 关键状态：所有LED闪烁 */
                break;
            default:
                break;
        }
    }
}

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

static void HMI_DisplaySystemStatus(void)
{
    char buffer[128];
    
    sprintf(buffer, "\r\n=== System Status ===\r\n");
    LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    
    /* 显示系统运行时间 */
    uint32_t timestamp = Rte_GetTimestamp();
    uint32_t seconds = timestamp / 1000U;
    uint32_t minutes = seconds / 60U;
    uint32_t hours = minutes / 60U;
    
    sprintf(buffer, "Uptime: %02d:%02d:%02d\r\n", 
            (int)(hours % 24U), 
            (int)(minutes % 60U), 
            (int)(seconds % 60U));
    LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    
    /* 显示系统时钟频率 */
    uint32_t system_clock;
    CLOCK_SYS_GetFreq(CORE_CLK, &system_clock);
    sprintf(buffer, "System Clock: %d MHz\r\n", (int)(system_clock / 1000000U));
    LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    
    sprintf(buffer, "====================\r\n");
    LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
}

static void HMI_DisplaySensorData(void)
{
    SensorData_t sensor_data;
    char buffer[256];
    
    if (Rte_Read_SensorData(&sensor_data) == E_OK) {
        sprintf(buffer, "\r\n=== Sensor Data ===\r\n");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Battery: %d mV\r\n", sensor_data.battery_voltage_mv);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Light: %d\r\n", sensor_data.ambient_light);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Temperature: %d C\r\n", sensor_data.temperature_celsius);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Humidity: %d%%\r\n", sensor_data.humidity_percent);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Switches: Door=%s, Window=%s, Light=%s\r\n",
                sensor_data.door_switch_status ? "ON" : "OFF",
                sensor_data.window_switch_status ? "ON" : "OFF",
                sensor_data.light_switch_status ? "ON" : "OFF");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        const char* validity_str;
        switch (sensor_data.validity) {
            case SENSOR_DATA_VALID: validity_str = "VALID"; break;
            case SENSOR_DATA_INVALID: validity_str = "INVALID"; break;
            case SENSOR_DATA_OUT_OF_RANGE: validity_str = "OUT_OF_RANGE"; break;
            case SENSOR_DATA_TIMEOUT: validity_str = "TIMEOUT"; break;
            default: validity_str = "UNKNOWN"; break;
        }
        sprintf(buffer, "Validity: %s\r\n", validity_str);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "==================\r\n");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    }
}

static void HMI_DisplayActuatorStatus(void)
{
    ActuatorState_t actuator_state;
    char buffer[256];
    
    if (Rte_Read_ActuatorState(&actuator_state) == E_OK) {
        sprintf(buffer, "\r\n=== Actuator Status ===\r\n");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        const char* headlight_str;
        switch (actuator_state.headlight_state) {
            case LIGHT_OFF: headlight_str = "OFF"; break;
            case LIGHT_ON: headlight_str = "ON"; break;
            case LIGHT_AUTO: headlight_str = "AUTO"; break;
            default: headlight_str = "UNKNOWN"; break;
        }
        sprintf(buffer, "Headlight: %s\r\n", headlight_str);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        const char* turn_signal_str;
        switch (actuator_state.turn_signal_state) {
            case TURN_SIGNAL_OFF: turn_signal_str = "OFF"; break;
            case TURN_SIGNAL_LEFT: turn_signal_str = "LEFT"; break;
            case TURN_SIGNAL_RIGHT: turn_signal_str = "RIGHT"; break;
            case TURN_SIGNAL_HAZARD: turn_signal_str = "HAZARD"; break;
            default: turn_signal_str = "UNKNOWN"; break;
        }
        sprintf(buffer, "Turn Signal: %s\r\n", turn_signal_str);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Brake Light: %s\r\n", actuator_state.brake_light_state ? "ON" : "OFF");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        const char* window_str;
        switch (actuator_state.window_state) {
            case WINDOW_CLOSED: window_str = "CLOSED"; break;
            case WINDOW_OPENING: window_str = "OPENING"; break;
            case WINDOW_CLOSING: window_str = "CLOSING"; break;
            case WINDOW_OPEN: window_str = "OPEN"; break;
            default: window_str = "UNKNOWN"; break;
        }
        sprintf(buffer, "Window: %s (%d%%)\r\n", window_str, actuator_state.window_position);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Door Lock: %s\r\n", actuator_state.door_lock_state ? "LOCKED" : "UNLOCKED");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Relays: R1=%s, R2=%s\r\n",
                actuator_state.relay1_state ? "ON" : "OFF",
                actuator_state.relay2_state ? "ON" : "OFF");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "======================\r\n");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    }
}

static void HMI_DisplaySafetyStatus(void)
{
    SafetyMonitorState_t safety_state;
    char buffer[256];
    
    if (Rte_Read_SafetyMonitorState(&safety_state) == E_OK) {
        sprintf(buffer, "\r\n=== Safety Status ===\r\n");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        const char* state_str;
        switch (safety_state.current_state) {
            case SAFETY_STATE_NORMAL: state_str = "NORMAL"; break;
            case SAFETY_STATE_WARNING: state_str = "WARNING"; break;
            case SAFETY_STATE_ERROR: state_str = "ERROR"; break;
            case SAFETY_STATE_SAFE: state_str = "SAFE"; break;
            case SAFETY_STATE_CRITICAL: state_str = "CRITICAL"; break;
            default: state_str = "UNKNOWN"; break;
        }
        sprintf(buffer, "State: %s\r\n", state_str);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Total Errors: %d\r\n", (int)safety_state.total_error_count);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Critical Errors: %d\r\n", (int)safety_state.critical_error_count);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Watchdog Refreshes: %d\r\n", (int)safety_state.watchdog_refresh_count);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Memory Check Fails: %d\r\n", (int)safety_state.memory_check_fail_count);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Task Timeouts: %d\r\n", (int)safety_state.task_timeout_count);
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "Emergency Shutdown: %s\r\n", 
                safety_state.emergency_shutdown_active ? "ACTIVE" : "INACTIVE");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
        
        sprintf(buffer, "====================\r\n");
        LPUART_DRV_SendDataBlocking(INST_LPUART1, (uint8_t*)buffer, strlen(buffer), 1000);
    }
}

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/