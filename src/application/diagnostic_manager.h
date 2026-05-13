/**
 * @file diagnostic_manager.h
 * @brief 诊断管理模块头文件
 * @details UDS诊断服务管理模块接口定义
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.0.0
 */

#ifndef DIAGNOSTIC_MANAGER_H
#define DIAGNOSTIC_MANAGER_H

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "Std_Types.h"

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
 * @brief 诊断消息结构体
 */
typedef struct
{
    uint32_t id;
    uint8_t data[8];
    uint8_t length;
} DiagnosticMessage_t;

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/* UDS服务标识符 */
#define UDS_SID_DIAGNOSTIC_SESSION_CONTROL  0x10U
#define UDS_SID_ECU_RESET                   0x11U
#define UDS_SID_CLEAR_DIAGNOSTIC_INFO       0x14U
#define UDS_SID_READ_DTC_INFO               0x19U
#define UDS_SID_READ_DATA_BY_IDENTIFIER     0x22U
#define UDS_SID_READ_MEMORY_BY_ADDRESS      0x23U
#define UDS_SID_SECURITY_ACCESS             0x27U
#define UDS_SID_COMMUNICATION_CONTROL       0x28U
#define UDS_SID_WRITE_DATA_BY_IDENTIFIER    0x2EU
#define UDS_SID_IO_CONTROL_BY_IDENTIFIER    0x2FU
#define UDS_SID_ROUTINE_CONTROL             0x31U
#define UDS_SID_REQUEST_DOWNLOAD            0x34U
#define UDS_SID_REQUEST_UPLOAD              0x35U
#define UDS_SID_TRANSFER_DATA               0x36U
#define UDS_SID_REQUEST_TRANSFER_EXIT       0x37U
#define UDS_SID_TESTER_PRESENT              0x3EU

/* 否定响应码 */
#define UDS_NRC_SERVICE_NOT_SUPPORTED       0x11U
#define UDS_NRC_SUB_FUNCTION_NOT_SUPPORTED  0x12U
#define UDS_NRC_INCORRECT_MESSAGE_LENGTH    0x13U
#define UDS_NRC_CONDITIONS_NOT_CORRECT      0x22U
#define UDS_NRC_REQUEST_OUT_OF_RANGE        0x31U
#define UDS_NRC_SECURITY_ACCESS_DENIED      0x33U
#define UDS_NRC_INVALID_KEY                 0x35U
#define UDS_NRC_EXCEED_NUMBER_OF_ATTEMPTS   0x36U
#define UDS_NRC_REQUIRED_TIME_DELAY         0x37U

/* 数据标识符 */
#define UDS_DID_VIN                         0xF190U
#define UDS_DID_ECU_SERIAL_NUMBER           0xF18CU
#define UDS_DID_ECU_SOFTWARE_VERSION        0xF195U
#define UDS_DID_ECU_HARDWARE_VERSION        0xF191U
#define UDS_DID_SUPPLIER_IDENTIFIER         0xF18AU
#define UDS_DID_SENSOR_DATA                 0x0100U
#define UDS_DID_ACTUATOR_STATUS             0x0101U

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/* 诊断会话类型 */
#define UDS_SESSION_DEFAULT                 0x01U
#define UDS_SESSION_PROGRAMMING             0x02U
#define UDS_SESSION_EXTENDED                0x03U

/* 安全访问级别 */
#define UDS_SECURITY_LEVEL_1                0x01U
#define UDS_SECURITY_LEVEL_2                0x02U

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/**
 * @brief 诊断会话状态枚举
 */
typedef enum
{
    DIAG_SESSION_DEFAULT = 0U,
    DIAG_SESSION_PROGRAMMING = 1U,
    DIAG_SESSION_EXTENDED = 2U
} DiagnosticSession_t;

/**
 * @brief 安全访问状态枚举
 */
typedef enum
{
    SECURITY_LOCKED = 0U,
    SECURITY_UNLOCKED = 1U,
    SECURITY_SEED_REQUESTED = 2U
} SecurityAccessState_t;

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
 * @brief 诊断状态结构体
 */
typedef struct
{
    DiagnosticSession_t current_session;    /**< 当前诊断会话 */
    SecurityAccessState_t security_state;   /**< 安全访问状态 */
    uint8_t security_level;                 /**< 安全访问级别 */
    uint32_t last_tester_present_time;      /**< 最后心跳时间 */
    boolean session_timeout_enabled;        /**< 会话超时使能 */
    uint32_t session_timeout_ms;            /**< 会话超时时间 */
} DiagnosticState_t;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

/**
 * @brief 诊断管理模块初始化
 * @param void
 * @return Std_ReturnType
 */
Std_ReturnType Diagnostic_Init(void);

/**
 * @brief 诊断主函数
 * @param void
 * @return void
 */
void Diagnostic_MainFunction(void);

/**
 * @brief 处理诊断消息
 * @param[in] message 诊断消息指针
 * @return void
 */
void Diagnostic_ProcessMessage(const DiagnosticMessage_t* message);

/**
 * @brief 处理心跳消息
 * @param void
 * @return void
 */
void Diagnostic_ProcessTesterPresent(void);

/**
 * @brief 发送正响应
 * @param[in] service_id 服务ID
 * @param[in] data 响应数据
 * @param[in] length 数据长度
 * @return Std_ReturnType
 */
Std_ReturnType Diagnostic_SendPositiveResponse(uint8_t service_id, const uint8_t* data, uint16_t length);

/**
 * @brief 发送否定响应
 * @param[in] service_id 服务ID
 * @param[in] nrc 否定响应码
 * @return Std_ReturnType
 */
Std_ReturnType Diagnostic_SendNegativeResponse(uint8_t service_id, uint8_t nrc);

/**
 * @brief 诊断会话控制服务
 * @param[in] session_type 会话类型
 * @return void
 */
void Diagnostic_SessionControl(uint8_t session_type);

/**
 * @brief 安全访问服务
 * @param[in] sub_function 子功能
 * @param[in] data 数据
 * @param[in] length 数据长度
 * @return void
 */
void Diagnostic_SecurityAccess(uint8_t sub_function, const uint8_t* data, uint16_t length);

/**
 * @brief 数据读取服务
 * @param[in] data_identifier 数据标识符
 * @return void
 */
void Diagnostic_ReadDataByIdentifier(uint16_t data_identifier);

/**
 * @brief 数据写入服务
 * @param[in] data_identifier 数据标识符
 * @param[in] data 数据
 * @param[in] length 数据长度
 * @return void
 */
void Diagnostic_WriteDataByIdentifier(uint16_t data_identifier, const uint8_t* data, uint16_t length);

/**
 * @brief 清除诊断信息服务
 * @param[in] group_of_dtc DTC组
 * @return void
 */
void Diagnostic_ClearDiagnosticInfo(uint32_t group_of_dtc);

/**
 * @brief 读取DTC信息服务
 * @param[in] sub_function 子功能
 * @return void
 */
void Diagnostic_ReadDTCInfo(uint8_t sub_function);

/**
 * @brief 获取诊断状态
 * @param void
 * @return DiagnosticState_t 诊断状态
 */
DiagnosticState_t Diagnostic_GetState(void);

#endif /* DIAGNOSTIC_MANAGER_H */