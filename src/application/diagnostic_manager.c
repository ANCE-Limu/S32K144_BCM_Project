/**
 * @file diagnostic_manager.c
 * @brief 诊断管理模块实现文件
 * @details UDS诊断服务管理模块实现
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.0.0
 */

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "diagnostic_manager.h"
#include "safety_monitor.h"
#include "rte_interface.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <stdio.h>

/* MACL Driver Includes */
#include "lpuart_driver.h"

/* Generated Code Includes - 使用PE自动生成的配置 */
extern lpuart_state_t lpuart1_State;

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/
static DiagnosticState_t g_diagnostic_state;
static boolean g_diagnostic_initialized = FALSE;

/* 安全访问种子和密钥 */
static uint32_t g_security_seed = 0U;
static const uint32_t g_security_key_algorithm = 0x12345678U;

/* ECU信息 */
static const char g_vin[] = "1HGBH41JXMN109186";
static const char g_ecu_serial[] = "BCM001234567890";
static const char g_software_version[] = "V1.0.0";
static const char g_hardware_version[] = "HW1.0";
static const char g_supplier_id[] = "SUPPLIER001";

/* 会话超时定时器 */
static uint32_t g_session_timer = 0U;
static const uint32_t g_session_timeout_default = 5000U; /* 5秒 */
static const uint32_t g_session_timeout_extended = 10000U; /* 10秒 */

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/
static uint32_t Diagnostic_GenerateSeed(void);
static boolean Diagnostic_ValidateKey(uint32_t seed, uint32_t key);
static void Diagnostic_ResetToDefaultSession(void);
static Std_ReturnType Diagnostic_ReadVIN(uint8_t* data, uint16_t* length);
static Std_ReturnType Diagnostic_ReadECUSerial(uint8_t* data, uint16_t* length);
static Std_ReturnType Diagnostic_ReadSoftwareVersion(uint8_t* data, uint16_t* length);
static Std_ReturnType Diagnostic_ReadHardwareVersion(uint8_t* data, uint16_t* length);
static Std_ReturnType Diagnostic_ReadSupplierID(uint8_t* data, uint16_t* length);
static Std_ReturnType Diagnostic_ReadSensorData(uint8_t* data, uint16_t* length);
static Std_ReturnType Diagnostic_ReadActuatorStatus(uint8_t* data, uint16_t* length);

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

Std_ReturnType Diagnostic_Init(void)
{
    /* 初始化诊断状态 */
    g_diagnostic_state.current_session = DIAG_SESSION_DEFAULT;
    g_diagnostic_state.security_state = SECURITY_LOCKED;
    g_diagnostic_state.security_level = 0U;
    g_diagnostic_state.last_tester_present_time = 0U;
    g_diagnostic_state.session_timeout_enabled = TRUE;
    g_diagnostic_state.session_timeout_ms = g_session_timeout_default;
    
    /* 重置会话定时器 */
    g_session_timer = 0U;
    
    /* 重置安全访问 */
    g_security_seed = 0U;
    
    /* 标记初始化完成 */
    g_diagnostic_initialized = TRUE;
    
    return E_OK;
}

void Diagnostic_MainFunction(void)
{
    if (!g_diagnostic_initialized) {
        return;
    }
    
    /* 会话超时管理 */
    if (g_diagnostic_state.session_timeout_enabled) {
        g_session_timer++;
        
        if (g_session_timer >= g_diagnostic_state.session_timeout_ms) {
            /* 会话超时，返回默认会话 */
            Diagnostic_ResetToDefaultSession();
        }
    }
    
    /* 更新RTE数据 */
    Rte_Write_DiagnosticState(&g_diagnostic_state);
}

void Diagnostic_ProcessMessage(const DiagnosticMessage_t* message)
{
    if (message == NULL || !g_diagnostic_initialized) {
        return;
    }
    
    uint8_t service_id = message->service_id;
    const uint8_t* data = message->data;
    uint16_t length = message->length;
    
    /* 重置会话定时器 */
    g_session_timer = 0U;
    
    /* 根据服务ID处理不同的UDS服务 */
    switch (service_id) {
        case UDS_SID_DIAGNOSTIC_SESSION_CONTROL:
            if (length >= 1U) {
                Diagnostic_SessionControl(data[0]);
            } else {
                Diagnostic_SendNegativeResponse(service_id, UDS_NRC_INCORRECT_MESSAGE_LENGTH);
            }
            break;
            
        case UDS_SID_SECURITY_ACCESS:
            if (length >= 1U) {
                Diagnostic_SecurityAccess(data[0], &data[1], length - 1U);
            } else {
                Diagnostic_SendNegativeResponse(service_id, UDS_NRC_INCORRECT_MESSAGE_LENGTH);
            }
            break;
            
        case UDS_SID_READ_DATA_BY_IDENTIFIER:
            if (length >= 2U) {
                uint16_t did = (data[0] << 8) | data[1];
                Diagnostic_ReadDataByIdentifier(did);
            } else {
                Diagnostic_SendNegativeResponse(service_id, UDS_NRC_INCORRECT_MESSAGE_LENGTH);
            }
            break;
            
        case UDS_SID_WRITE_DATA_BY_IDENTIFIER:
            if (length >= 2U) {
                uint16_t did = (data[0] << 8) | data[1];
                Diagnostic_WriteDataByIdentifier(did, &data[2], length - 2U);
            } else {
                Diagnostic_SendNegativeResponse(service_id, UDS_NRC_INCORRECT_MESSAGE_LENGTH);
            }
            break;
            
        case UDS_SID_CLEAR_DIAGNOSTIC_INFO:
            if (length >= 3U) {
                uint32_t group_of_dtc = (data[0] << 16) | (data[1] << 8) | data[2];
                Diagnostic_ClearDiagnosticInfo(group_of_dtc);
            } else {
                Diagnostic_SendNegativeResponse(service_id, UDS_NRC_INCORRECT_MESSAGE_LENGTH);
            }
            break;
            
        case UDS_SID_READ_DTC_INFO:
            if (length >= 1U) {
                Diagnostic_ReadDTCInfo(data[0]);
            } else {
                Diagnostic_SendNegativeResponse(service_id, UDS_NRC_INCORRECT_MESSAGE_LENGTH);
            }
            break;
            
        case UDS_SID_TESTER_PRESENT:
            /* 心跳消息，重置定时器即可 */
            Diagnostic_SendPositiveResponse(service_id, NULL, 0U);
            break;
            
        default:
            Diagnostic_SendNegativeResponse(service_id, UDS_NRC_SERVICE_NOT_SUPPORTED);
            break;
    }
}

void Diagnostic_ProcessTesterPresent(void)
{
    /* 更新最后心跳时间 */
    g_diagnostic_state.last_tester_present_time = Rte_GetTimestamp();
}

Std_ReturnType Diagnostic_SendPositiveResponse(uint8_t service_id, const uint8_t* data, uint16_t length)
{
    uint8_t response_buffer[256];
    uint16_t response_length = 0U;
    
    /* 构造正响应 */
    response_buffer[0] = service_id + 0x40U; /* 正响应 = 服务ID + 0x40 */
    response_length = 1U;
    
    /* 添加响应数据 */
    if (data != NULL && length > 0U && (length + 1U) <= sizeof(response_buffer)) {
        memcpy(&response_buffer[1], data, length);
        response_length += length;
    }
    
    /* 发送响应 */
    return LPUART_DRV_SendData(INST_LPUART1, response_buffer, response_length);
}

Std_ReturnType Diagnostic_SendNegativeResponse(uint8_t service_id, uint8_t nrc)
{
    uint8_t response_buffer[3];
    
    /* 构造否定响应 */
    response_buffer[0] = 0x7FU; /* 否定响应标识 */
    response_buffer[1] = service_id;
    response_buffer[2] = nrc;
    
    /* 发送响应 */
    return LPUART_DRV_SendData(INST_LPUART1, response_buffer, 3U);
}

void Diagnostic_SessionControl(uint8_t session_type)
{
    uint8_t response_data[2];
    
    switch (session_type) {
        case UDS_SESSION_DEFAULT:
            g_diagnostic_state.current_session = DIAG_SESSION_DEFAULT;
            g_diagnostic_state.session_timeout_ms = g_session_timeout_default;
            g_diagnostic_state.security_state = SECURITY_LOCKED;
            g_diagnostic_state.security_level = 0U;
            break;
            
        case UDS_SESSION_EXTENDED:
            g_diagnostic_state.current_session = DIAG_SESSION_EXTENDED;
            g_diagnostic_state.session_timeout_ms = g_session_timeout_extended;
            break;
            
        case UDS_SESSION_PROGRAMMING:
            /* 编程会话需要安全访问 */
            if (g_diagnostic_state.security_state == SECURITY_UNLOCKED) {
                g_diagnostic_state.current_session = DIAG_SESSION_PROGRAMMING;
                g_diagnostic_state.session_timeout_ms = g_session_timeout_extended;
            } else {
                Diagnostic_SendNegativeResponse(UDS_SID_DIAGNOSTIC_SESSION_CONTROL, 
                                                UDS_NRC_SECURITY_ACCESS_DENIED);
                return;
            }
            break;
            
        default:
            Diagnostic_SendNegativeResponse(UDS_SID_DIAGNOSTIC_SESSION_CONTROL, 
                                            UDS_NRC_SUB_FUNCTION_NOT_SUPPORTED);
            return;
    }
    
    /* 发送正响应 */
    response_data[0] = session_type;
    response_data[1] = 0x00U; /* 会话参数 */
    
    Diagnostic_SendPositiveResponse(UDS_SID_DIAGNOSTIC_SESSION_CONTROL, response_data, 2U);
}

void Diagnostic_SecurityAccess(uint8_t sub_function, const uint8_t* data, uint16_t length)
{
    uint8_t response_data[6];
    uint16_t response_length = 0U;
    
    if ((sub_function & 0x01U) == 0x01U) {
        /* 奇数子功能：请求种子 */
        uint8_t security_level = (sub_function + 1U) / 2U;
        
        if (security_level == UDS_SECURITY_LEVEL_1) {
            /* 生成种子 */
            g_security_seed = Diagnostic_GenerateSeed();
            g_diagnostic_state.security_state = SECURITY_SEED_REQUESTED;
            g_diagnostic_state.security_level = security_level;
            
            /* 发送种子 */
            response_data[0] = sub_function;
            response_data[1] = (uint8_t)(g_security_seed >> 24);
            response_data[2] = (uint8_t)(g_security_seed >> 16);
            response_data[3] = (uint8_t)(g_security_seed >> 8);
            response_data[4] = (uint8_t)(g_security_seed & 0xFFU);
            response_length = 5U;
            
            Diagnostic_SendPositiveResponse(UDS_SID_SECURITY_ACCESS, response_data, response_length);
        } else {
            Diagnostic_SendNegativeResponse(UDS_SID_SECURITY_ACCESS, UDS_NRC_SUB_FUNCTION_NOT_SUPPORTED);
        }
    } else {
        /* 偶数子功能：发送密钥 */
        if (length >= 4U && g_diagnostic_state.security_state == SECURITY_SEED_REQUESTED) {
            uint32_t received_key = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
            
            if (Diagnostic_ValidateKey(g_security_seed, received_key)) {
                /* 密钥正确，解锁安全访问 */
                g_diagnostic_state.security_state = SECURITY_UNLOCKED;
                
                response_data[0] = sub_function;
                response_length = 1U;
                
                Diagnostic_SendPositiveResponse(UDS_SID_SECURITY_ACCESS, response_data, response_length);
            } else {
                /* 密钥错误 */
                g_diagnostic_state.security_state = SECURITY_LOCKED;
                Diagnostic_SendNegativeResponse(UDS_SID_SECURITY_ACCESS, UDS_NRC_INVALID_KEY);
            }
        } else {
            Diagnostic_SendNegativeResponse(UDS_SID_SECURITY_ACCESS, UDS_NRC_CONDITIONS_NOT_CORRECT);
        }
    }
}

void Diagnostic_ReadDataByIdentifier(uint16_t data_identifier)
{
    uint8_t response_data[256];
    uint16_t response_length = 0U;
    Std_ReturnType result = E_NOT_OK;
    
    /* DID放在响应数据的前两个字节 */
    response_data[0] = (uint8_t)(data_identifier >> 8);
    response_data[1] = (uint8_t)(data_identifier & 0xFFU);
    response_length = 2U;
    
    /* 根据DID读取相应数据 */
    switch (data_identifier) {
        case UDS_DID_VIN:
            result = Diagnostic_ReadVIN(&response_data[2], &response_length);
            break;
            
        case UDS_DID_ECU_SERIAL_NUMBER:
            result = Diagnostic_ReadECUSerial(&response_data[2], &response_length);
            break;
            
        case UDS_DID_ECU_SOFTWARE_VERSION:
            result = Diagnostic_ReadSoftwareVersion(&response_data[2], &response_length);
            break;
            
        case UDS_DID_ECU_HARDWARE_VERSION:
            result = Diagnostic_ReadHardwareVersion(&response_data[2], &response_length);
            break;
            
        case UDS_DID_SUPPLIER_IDENTIFIER:
            result = Diagnostic_ReadSupplierID(&response_data[2], &response_length);
            break;
            
        case UDS_DID_SENSOR_DATA:
            result = Diagnostic_ReadSensorData(&response_data[2], &response_length);
            break;
            
        case UDS_DID_ACTUATOR_STATUS:
            result = Diagnostic_ReadActuatorStatus(&response_data[2], &response_length);
            break;
            
        default:
            Diagnostic_SendNegativeResponse(UDS_SID_READ_DATA_BY_IDENTIFIER, UDS_NRC_REQUEST_OUT_OF_RANGE);
            return;
    }
    
    if (result == E_OK) {
        response_length += 2U; /* 加上DID的2个字节 */
        Diagnostic_SendPositiveResponse(UDS_SID_READ_DATA_BY_IDENTIFIER, response_data, response_length);
    } else {
        Diagnostic_SendNegativeResponse(UDS_SID_READ_DATA_BY_IDENTIFIER, UDS_NRC_CONDITIONS_NOT_CORRECT);
    }
}

void Diagnostic_WriteDataByIdentifier(uint16_t data_identifier, const uint8_t* data, uint16_t length)
{
    uint8_t response_data[2];
    
    /* 检查安全访问 */
    if (g_diagnostic_state.security_state != SECURITY_UNLOCKED) {
        Diagnostic_SendNegativeResponse(UDS_SID_WRITE_DATA_BY_IDENTIFIER, UDS_NRC_SECURITY_ACCESS_DENIED);
        return;
    }
    
    /* 根据DID写入相应数据 */
    switch (data_identifier) {
        case UDS_DID_SENSOR_DATA:
        case UDS_DID_ACTUATOR_STATUS:
            /* 这些DID通常是只读的 */
            Diagnostic_SendNegativeResponse(UDS_SID_WRITE_DATA_BY_IDENTIFIER, UDS_NRC_CONDITIONS_NOT_CORRECT);
            return;
            
        default:
            Diagnostic_SendNegativeResponse(UDS_SID_WRITE_DATA_BY_IDENTIFIER, UDS_NRC_REQUEST_OUT_OF_RANGE);
            return;
    }
    
    /* 发送正响应 */
    response_data[0] = (uint8_t)(data_identifier >> 8);
    response_data[1] = (uint8_t)(data_identifier & 0xFFU);
    
    Diagnostic_SendPositiveResponse(UDS_SID_WRITE_DATA_BY_IDENTIFIER, response_data, 2U);
}

void Diagnostic_ClearDiagnosticInfo(uint32_t group_of_dtc)
{
    /* 检查安全访问 */
    if (g_diagnostic_state.security_state != SECURITY_UNLOCKED) {
        Diagnostic_SendNegativeResponse(UDS_SID_CLEAR_DIAGNOSTIC_INFO, UDS_NRC_SECURITY_ACCESS_DENIED);
        return;
    }
    
    /* 清除DTC */
    if (group_of_dtc == 0xFFFFFFU) {
        /* 清除所有DTC */
        Safety_ClearAllErrors();
    } else {
        /* 清除特定组的DTC */
        Safety_ClearError((uint16_t)group_of_dtc);
    }
    
    /* 发送正响应 */
    Diagnostic_SendPositiveResponse(UDS_SID_CLEAR_DIAGNOSTIC_INFO, NULL, 0U);
}

void Diagnostic_ReadDTCInfo(uint8_t sub_function)
{
    uint8_t response_data[256];
    uint16_t response_length = 1U;
    
    response_data[0] = sub_function;
    
    switch (sub_function) {
        case 0x01U: /* reportNumberOfDTCByStatusMask */
            /* 简化实现：返回固定的DTC数量 */
            response_data[1] = 0x00U; /* DTC格式标识符 */
            response_data[2] = 0x00U; /* DTC数量高字节 */
            response_data[3] = 0x01U; /* DTC数量低字节 */
            response_length = 4U;
            break;
            
        case 0x02U: /* reportDTCByStatusMask */
            /* 简化实现：返回一个示例DTC */
            response_data[1] = 0x00U; /* DTC格式标识符 */
            response_data[2] = 0x12U; /* DTC高字节 */
            response_data[3] = 0x34U; /* DTC中字节 */
            response_data[4] = 0x56U; /* DTC低字节 */
            response_data[5] = 0x08U; /* DTC状态字节 */
            response_length = 6U;
            break;
            
        default:
            Diagnostic_SendNegativeResponse(UDS_SID_READ_DTC_INFO, UDS_NRC_SUB_FUNCTION_NOT_SUPPORTED);
            return;
    }
    
    Diagnostic_SendPositiveResponse(UDS_SID_READ_DTC_INFO, response_data, response_length);
}

DiagnosticState_t Diagnostic_GetState(void)
{
    return g_diagnostic_state;
}

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

static uint32_t Diagnostic_GenerateSeed(void)
{
    /* 简化的种子生成算法 */
    static uint32_t seed_counter = 0U;
    seed_counter++;
    
    uint32_t timestamp = Rte_GetTimestamp();
    return (timestamp ^ g_security_key_algorithm ^ seed_counter);
}

static boolean Diagnostic_ValidateKey(uint32_t seed, uint32_t key)
{
    /* 简化的密钥验证算法 */
    uint32_t expected_key = seed ^ g_security_key_algorithm;
    return (key == expected_key);
}

static void Diagnostic_ResetToDefaultSession(void)
{
    g_diagnostic_state.current_session = DIAG_SESSION_DEFAULT;
    g_diagnostic_state.security_state = SECURITY_LOCKED;
    g_diagnostic_state.security_level = 0U;
    g_diagnostic_state.session_timeout_ms = g_session_timeout_default;
    g_session_timer = 0U;
}

static Std_ReturnType Diagnostic_ReadVIN(uint8_t* data, uint16_t* length)
{
    if (data == NULL || length == NULL) {
        return E_NOT_OK;
    }
    
    uint16_t vin_length = strlen(g_vin);
    if (vin_length <= 253U) { /* 256 - 2(DID) - 1(余量) */
        memcpy(data, g_vin, vin_length);
        *length = vin_length;
        return E_OK;
    }
    
    return E_NOT_OK;
}

static Std_ReturnType Diagnostic_ReadECUSerial(uint8_t* data, uint16_t* length)
{
    if (data == NULL || length == NULL) {
        return E_NOT_OK;
    }
    
    uint16_t serial_length = strlen(g_ecu_serial);
    if (serial_length <= 253U) {
        memcpy(data, g_ecu_serial, serial_length);
        *length = serial_length;
        return E_OK;
    }
    
    return E_NOT_OK;
}

static Std_ReturnType Diagnostic_ReadSoftwareVersion(uint8_t* data, uint16_t* length)
{
    if (data == NULL || length == NULL) {
        return E_NOT_OK;
    }
    
    uint16_t version_length = strlen(g_software_version);
    if (version_length <= 253U) {
        memcpy(data, g_software_version, version_length);
        *length = version_length;
        return E_OK;
    }
    
    return E_NOT_OK;
}

static Std_ReturnType Diagnostic_ReadHardwareVersion(uint8_t* data, uint16_t* length)
{
    if (data == NULL || length == NULL) {
        return E_NOT_OK;
    }
    
    uint16_t version_length = strlen(g_hardware_version);
    if (version_length <= 253U) {
        memcpy(data, g_hardware_version, version_length);
        *length = version_length;
        return E_OK;
    }
    
    return E_NOT_OK;
}

static Std_ReturnType Diagnostic_ReadSupplierID(uint8_t* data, uint16_t* length)
{
    if (data == NULL || length == NULL) {
        return E_NOT_OK;
    }
    
    uint16_t supplier_length = strlen(g_supplier_id);
    if (supplier_length <= 253U) {
        memcpy(data, g_supplier_id, supplier_length);
        *length = supplier_length;
        return E_OK;
    }
    
    return E_NOT_OK;
}

static Std_ReturnType Diagnostic_ReadSensorData(uint8_t* data, uint16_t* length)
{
    if (data == NULL || length == NULL) {
        return E_NOT_OK;
    }
    
    SensorData_t sensor_data;
    if (Rte_Read_SensorData(&sensor_data) == E_OK) {
        /* 打包传感器数据 */
        data[0] = (uint8_t)(sensor_data.battery_voltage_mv >> 8);
        data[1] = (uint8_t)(sensor_data.battery_voltage_mv & 0xFFU);
        data[2] = (uint8_t)(sensor_data.ambient_light >> 8);
        data[3] = (uint8_t)(sensor_data.ambient_light & 0xFFU);
        data[4] = (uint8_t)sensor_data.temperature_celsius;
        data[5] = sensor_data.humidity_percent;
        data[6] = (sensor_data.door_switch_status ? 0x01U : 0x00U) |
                  (sensor_data.window_switch_status ? 0x02U : 0x00U) |
                  (sensor_data.light_switch_status ? 0x04U : 0x00U);
        data[7] = (uint8_t)sensor_data.validity;
        
        *length = 8U;
        return E_OK;
    }
    
    return E_NOT_OK;
}

static Std_ReturnType Diagnostic_ReadActuatorStatus(uint8_t* data, uint16_t* length)
{
    if (data == NULL || length == NULL) {
        return E_NOT_OK;
    }
    
    ActuatorState_t actuator_state;
    if (Rte_Read_ActuatorState(&actuator_state) == E_OK) {
        /* 打包执行器状态数据 */
        data[0] = (uint8_t)actuator_state.headlight_state;
        data[1] = (uint8_t)actuator_state.turn_signal_state;
        data[2] = actuator_state.brake_light_state ? 1U : 0U;
        data[3] = (uint8_t)actuator_state.window_state;
        data[4] = actuator_state.window_position;
        data[5] = actuator_state.door_lock_state ? 1U : 0U;
        data[6] = actuator_state.relay1_state ? 1U : 0U;
        data[7] = actuator_state.relay2_state ? 1U : 0U;
        
        *length = 8U;
        return E_OK;
    }
    
    return E_NOT_OK;
}

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/