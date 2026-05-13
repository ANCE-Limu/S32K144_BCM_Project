/**
 * @file actuator_controller.h
 * @brief 执行器控制模块头文件
 * @details 车身执行器控制模块接口定义
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.0.0
 */

#ifndef ACTUATOR_CONTROLLER_H
#define ACTUATOR_CONTROLLER_H

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "Std_Types.h"
#include "sensor_manager.h"

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/**
 * @brief 执行器控制器状态枚举
 */
typedef enum
{
    ACTUATOR_CONTROLLER_STATE_UNINIT = 0U,
    ACTUATOR_CONTROLLER_STATE_READY = 1U,
    ACTUATOR_CONTROLLER_STATE_ERROR = 2U
} ActuatorControllerState_t;

/**
 * @brief 车灯状态枚举
 */
typedef enum
{
    LIGHT_OFF = 0U,
    LIGHT_ON = 1U,
    LIGHT_AUTO = 2U
} LightState_t;

/**
 * @brief 转向灯状态枚举
 */
typedef enum
{
    TURN_SIGNAL_OFF = 0U,
    TURN_SIGNAL_LEFT = 1U,
    TURN_SIGNAL_RIGHT = 2U,
    TURN_SIGNAL_HAZARD = 3U
} TurnSignalState_t;

/**
 * @brief 车窗状态枚举
 */
typedef enum
{
    WINDOW_CLOSED = 0U,
    WINDOW_OPENING = 1U,
    WINDOW_CLOSING = 2U,
    WINDOW_OPEN = 3U
} WindowState_t;

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
 * @brief 执行器状态结构体
 */
typedef struct
{
    LightState_t headlight_state;           /**< 前照灯状态 */
    TurnSignalState_t turn_signal_state;    /**< 转向灯状态 */
    boolean brake_light_state;              /**< 刹车灯状态 */
    WindowState_t window_state;             /**< 车窗状态 */
    uint8_t window_position;                /**< 车窗位置(0-100%) */
    boolean door_lock_state;                /**< 车门锁状态 */
    boolean relay1_state;                   /**< 继电器1状态 */
    boolean relay2_state;                   /**< 继电器2状态 */
    uint32_t last_update_time;              /**< 最后更新时间 */
} ActuatorState_t;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

/**
 * @brief 执行器控制模块初始化
 * @param void
 * @return Std_ReturnType
 */
Std_ReturnType Actuator_Init(void);

/**
 * @brief 执行器主函数
 * @param void
 * @return void
 */
void Actuator_MainFunction(void);

/**
 * @brief 处理传感器数据
 * @param[in] sensor_data 传感器数据指针
 * @return void
 */
void Actuator_ProcessSensorData(const SensorData_t* sensor_data);

/**
 * @brief 处理按键输入
 * @param void
 * @return void
 */
void Actuator_ProcessKeyInput(void);

/**
 * @brief 处理KEY1按键
 * @param void
 * @return void
 */
void Actuator_ProcessKey1(void);

/**
 * @brief 处理KEY2按键
 * @param void
 * @return void
 */
void Actuator_ProcessKey2(void);

/**
 * @brief 处理KEY3按键
 * @param void
 * @return void
 */
void Actuator_ProcessKey3(void);

/**
 * @brief 设置前照灯状态
 * @param[in] state 前照灯状态
 * @return Std_ReturnType
 */
Std_ReturnType Actuator_SetHeadlight(LightState_t state);

/**
 * @brief 设置转向灯状态
 * @param[in] state 转向灯状态
 * @return Std_ReturnType
 */
Std_ReturnType Actuator_SetTurnSignal(TurnSignalState_t state);

/**
 * @brief 设置刹车灯状态
 * @param[in] state 刹车灯状态
 * @return Std_ReturnType
 */
Std_ReturnType Actuator_SetBrakeLight(boolean state);

/**
 * @brief 设置车窗位置
 * @param[in] position 车窗位置(0-100%)
 * @return Std_ReturnType
 */
Std_ReturnType Actuator_SetWindowPosition(uint8_t position);

/**
 * @brief 设置车门锁状态
 * @param[in] state 车门锁状态
 * @return Std_ReturnType
 */
Std_ReturnType Actuator_SetDoorLock(boolean state);

/**
 * @brief 获取执行器状态
 * @param void
 * @return ActuatorState_t 执行器状态
 */
ActuatorState_t Actuator_GetState(void);

#endif /* ACTUATOR_CONTROLLER_H */