/**
 * @file safety_monitor.h
 * @brief 安全监控模块头文件
 * @details ISO26262功能安全监控模块接口定义
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.0.0
 */

#ifndef SAFETY_MONITOR_H
#define SAFETY_MONITOR_H

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "Std_Types.h"

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/* 安全监控阈值 */
#define SAFETY_TASK_MONITOR_TIMEOUT_MS      100U
#define SAFETY_WATCHDOG_TIMEOUT_MS          1000U
#define SAFETY_MAX_ERROR_COUNT              5U
#define SAFETY_MEMORY_CHECK_PATTERN         0xA5A5A5A5U

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/**
 * @brief 安全状态枚举
 */
typedef enum
{
    SAFETY_STATE_NORMAL = 0U,
    SAFETY_STATE_WARNING = 1U,
    SAFETY_STATE_ERROR = 2U,
    SAFETY_STATE_CRITICAL = 3U
} SafetyState_t;

/**
 * @brief ASIL等级枚举
 */
typedef enum
{
    ASIL_QM = 0U,       /**< Quality Management */
    ASIL_A = 1U,        /**< ASIL A */
    ASIL_B = 2U,        /**< ASIL B */
    ASIL_C = 3U,        /**< ASIL C */
    ASIL_D = 4U         /**< ASIL D */
} ASILLevel_t;

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
 * @brief 错误信息结构体
 */
typedef struct
{
    uint16_t error_code;            /**< 错误代码 */
    ASILLevel_t asil_level;         /**< ASIL等级 */
    uint32_t timestamp;             /**< 时间戳 */
    uint32_t occurrence_count;      /**< 发生次数 */
    boolean is_active;              /**< 是否激活 */
} ErrorInfo_t;

/**
 * @brief 任务监控信息结构体
 */
typedef struct
{
    const char* task_name;          /**< 任务名称 */
    uint32_t last_alive_time;       /**< 最后活跃时间 */
    uint32_t timeout_threshold;     /**< 超时阈值 */
    boolean is_monitored;           /**< 是否监控 */
    boolean is_alive;               /**< 是否活跃 */
} TaskMonitorInfo_t;

/**
 * @brief 安全监控状态结构体
 */
typedef struct
{
    SafetyState_t current_state;            /**< 当前安全状态 */
    uint32_t total_error_count;             /**< 总错误计数 */
    uint32_t critical_error_count;          /**< 关键错误计数 */
    uint32_t watchdog_refresh_count;        /**< 看门狗刷新计数 */
    uint32_t memory_check_fail_count;       /**< 内存检查失败计数 */
    uint32_t task_timeout_count;            /**< 任务超时计数 */
    boolean emergency_shutdown_active;      /**< 紧急关机激活 */
} SafetyMonitorState_t;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

/**
 * @brief 安全监控模块初始化
 * @param void
 * @return Std_ReturnType
 */
Std_ReturnType Safety_Init(void);

/**
 * @brief 安全监控任务
 * @param void
 * @return void
 */
void Safety_MonitorTask(void);

/**
 * @brief 报告错误
 * @param[in] error_code 错误代码
 * @return void
 */
void Safety_ReportError(uint16_t error_code);

/**
 * @brief 报告关键错误
 * @param[in] error_code 错误代码
 * @param[in] asil_level ASIL等级
 * @return void
 */
void Safety_ReportCriticalError(uint16_t error_code, ASILLevel_t asil_level);

/**
 * @brief 任务活跃信号
 * @param[in] task_name 任务名称
 * @return void
 */
void Safety_TaskAlive(const char* task_name);

/**
 * @brief 内存完整性检查
 * @param void
 * @return boolean TRUE-检查通过, FALSE-检查失败
 */
boolean Safety_MemoryIntegrityCheck(void);

/**
 * @brief 硬件自检
 * @param void
 * @return boolean TRUE-自检通过, FALSE-自检失败
 */
boolean Safety_HardwareSelfTest(void);

/**
 * @brief 进入安全状态
 * @param[in] reason 进入原因
 * @return void
 */
void Safety_EnterSafeState(uint16_t reason);

/**
 * @brief 退出安全状态
 * @param void
 * @return Std_ReturnType
 */
Std_ReturnType Safety_ExitSafeState(void);

/**
 * @brief 紧急关机
 * @param[in] reason 关机原因
 * @return void
 */
void Safety_EmergencyShutdown(uint16_t reason);

/**
 * @brief 获取安全监控状态
 * @param void
 * @return SafetyMonitorState_t 安全监控状态
 */
SafetyMonitorState_t Safety_GetMonitorState(void);

/**
 * @brief 获取错误信息
 * @param[in] error_code 错误代码
 * @param[out] error_info 错误信息
 * @return Std_ReturnType
 */
Std_ReturnType Safety_GetErrorInfo(uint16_t error_code, ErrorInfo_t* error_info);

/**
 * @brief 清除错误
 * @param[in] error_code 错误代码
 * @return Std_ReturnType
 */
Std_ReturnType Safety_ClearError(uint16_t error_code);

/**
 * @brief 清除所有错误
 * @param void
 * @return void
 */
void Safety_ClearAllErrors(void);

/**
 * @brief 检查ASIL等级
 * @param[in] function_id 功能ID
 * @return ASILLevel_t ASIL等级
 */
ASILLevel_t Safety_GetASILLevel(uint16_t function_id);

/**
 * @brief 故障注入测试
 * @param[in] fault_type 故障类型
 * @return void
 */
void Safety_InjectFault(uint8_t fault_type);

#endif /* SAFETY_MONITOR_H */