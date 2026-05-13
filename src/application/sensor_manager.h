/**
 * @file sensor_manager.h
 * @brief 传感器管理模块头文件
 * @details 传感器数据采集和处理模块接口定义
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.1.0
 */

#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "Std_Types.h"

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/* 传感器数据有效性阈值 */
#define BATTERY_VOLTAGE_MIN_MV          9000U
#define BATTERY_VOLTAGE_MAX_MV          16000U
#define AMBIENT_LIGHT_MAX_VALUE         4095U
#define TEMPERATURE_MIN_CELSIUS         -40
#define TEMPERATURE_MAX_CELSIUS         85

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/**
 * @brief 传感器管理器状态枚举
 */
typedef enum
{
    SENSOR_MANAGER_STATE_UNINIT = 0U,
    SENSOR_MANAGER_STATE_READY = 1U,
    SENSOR_MANAGER_STATE_ERROR = 2U
} SensorManagerState_t;

/**
 * @brief 传感器数据有效性枚举
 */
typedef enum
{
    SENSOR_DATA_VALID = 0U,
    SENSOR_DATA_INVALID = 1U,
    SENSOR_DATA_OUT_OF_RANGE = 2U,
    SENSOR_DATA_TIMEOUT = 3U
} SensorDataValidity_t;

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
 * @brief 传感器数据结构体
 */
typedef struct
{
    uint16_t battery_voltage_mv;        /**< 电池电压(mV) */
    uint16_t ambient_light;             /**< 环境光强度(0-4095) */
    sint8_t temperature_celsius;        /**< 温度(°C) */
    uint8_t humidity_percent;           /**< 湿度(%) */
    boolean door_switch_status;         /**< 车门开关状态 */
    boolean window_switch_status;       /**< 车窗开关状态 */
    boolean light_switch_status;        /**< 灯光开关状态 */
    uint32_t timestamp;                 /**< 时间戳 */
    SensorDataValidity_t validity;      /**< 数据有效性 */
} SensorData_t;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

/**
 * @brief 传感器管理模块初始化
 * @param void
 * @return Std_ReturnType
 */
Std_ReturnType Sensor_Init(void);

/**
 * @brief 采集传感器数据
 * @param[out] data 传感器数据指针
 * @return Std_ReturnType
 */
Std_ReturnType Sensor_CollectData(SensorData_t* data);

/**
 * @brief 传感器主函数
 * @param void
 * @return void
 */
void Sensor_MainFunction(void);

/**
 * @brief 获取传感器管理器状态
 * @param void
 * @return SensorManagerState_t 传感器管理器状态
 */
SensorManagerState_t Sensor_GetState(void);

/**
 * @brief 获取电池电压
 * @param void
 * @return uint16_t 电池电压(mV)
 */
uint16_t Sensor_GetBatteryVoltage(void);

/**
 * @brief 获取环境光强度
 * @param void
 * @return uint16_t 环境光强度
 */
uint16_t Sensor_GetAmbientLight(void);

/**
 * @brief 获取温度
 * @param void
 * @return sint8_t 温度(°C)
 */
sint8_t Sensor_GetTemperature(void);

/**
 * @brief 获取开关状态
 * @param[out] door_switch 车门开关状态
 * @param[out] window_switch 车窗开关状态
 * @param[out] light_switch 灯光开关状态
 * @return void
 */
void Sensor_GetSwitchStatus(boolean* door_switch, boolean* window_switch, boolean* light_switch);

#endif /* SENSOR_MANAGER_H */