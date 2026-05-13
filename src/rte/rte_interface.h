/**
 * @file rte_interface.h
 * @brief RTE接口定义文件
 * @details AUTOSAR运行时环境接口定义，实现软件组件间的数据交换
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 2.0.0
 */

#ifndef RTE_INTERFACE_H
#define RTE_INTERFACE_H

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "Std_Types.h"
#include "sensor_manager.h"
#include "actuator_controller.h"

/* Forward declarations for types used in RTE interfaces */
typedef struct DiagnosticState_s DiagnosticState_t;
typedef struct SafetyMonitorState_s SafetyMonitorState_t;

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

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

/**
 * @brief RTE初始化
 * @details 初始化RTE运行时环境
 * @param void
 * @return Std_ReturnType
 * @retval E_OK 初始化成功
 * @retval E_NOT_OK 初始化失败
 */
Std_ReturnType Rte_Init(void);

/*==================================================================================================
*                                    传感器数据接口
==================================================================================================*/

/**
 * @brief 写入传感器数据
 * @details 传感器管理SWC写入传感器数据的RTE接口
 * @param[in] data 传感器数据指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Write_SensorData(const SensorData_t* data);

/**
 * @brief 读取传感器数据
 * @details 其他SWC读取传感器数据的RTE接口
 * @param[out] data 传感器数据指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Read_SensorData(SensorData_t* data);

/*==================================================================================================
*                                    执行器状态接口
==================================================================================================*/

/**
 * @brief 写入执行器状态
 * @details 执行器控制SWC写入执行器状态的RTE接口
 * @param[in] state 执行器状态指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Write_ActuatorState(const ActuatorState_t* state);

/**
 * @brief 读取执行器状态
 * @details 其他SWC读取执行器状态的RTE接口
 * @param[out] state 执行器状态指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Read_ActuatorState(ActuatorState_t* state);

/*==================================================================================================
*                                    诊断状态接口
==================================================================================================*/

/**
 * @brief 写入诊断消息
 * @details 诊断管理SWC写入诊断消息的RTE接口
 * @param[in] message 诊断消息指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Write_DiagnosticMessage(const DiagnosticMessage_t* message);

/**
 * @brief 读取诊断消息
 * @details 其他SWC读取诊断消息的RTE接口
 * @param[out] message 诊断消息指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Read_DiagnosticMessage(DiagnosticMessage_t* message);

/*==================================================================================================
*                                    函数调用接口
==================================================================================================*/

/**
 * @brief 设置前照灯状态
 * @details 其他SWC调用执行器控制的前照灯设置接口
 * @param[in] state 前照灯状态
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Call_SetHeadlight(LightState_t state);

/**
 * @brief 设置转向灯状态
 * @details 其他SWC调用执行器控制的转向灯设置接口
 * @param[in] state 转向灯状态
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Call_SetTurnSignal(TurnSignalState_t state);

/**
 * @brief 设置车窗位置
 * @details 其他SWC调用执行器控制的车窗位置设置接口
 * @param[in] position 车窗位置(0-100%)
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Call_SetWindowPosition(uint8_t position);

/**
 * @brief 设置车门锁状态
 * @details 其他SWC调用执行器控制的车门锁设置接口
 * @param[in] state 车门锁状态
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Call_SetDoorLock(boolean state);

/*==================================================================================================
*                                    诊断状态接口
==================================================================================================*/

/**
 * @brief 写入诊断状态
 * @details 诊断管理SWC写入诊断状态的RTE接口
 * @param[in] state 诊断状态指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Write_DiagnosticState(const DiagnosticState_t* state);

/**
 * @brief 读取诊断状态
 * @details 其他SWC读取诊断状态的RTE接口
 * @param[out] state 诊断状态指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Read_DiagnosticState(DiagnosticState_t* state);

/*==================================================================================================
*                                    安全监控状态接口
==================================================================================================*/

/**
 * @brief 写入安全监控状态
 * @details 安全监控SWC写入安全监控状态的RTE接口
 * @param[in] state 安全监控状态指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Write_SafetyMonitorState(const SafetyMonitorState_t* state);

/**
 * @brief 读取安全监控状态
 * @details 其他SWC读取安全监控状态的RTE接口
 * @param[out] state 安全监控状态指针
 * @return Std_ReturnType
 */
Std_ReturnType Rte_Read_SafetyMonitorState(SafetyMonitorState_t* state);

/*==================================================================================================
*                                    时间戳接口
==================================================================================================*/

/**
 * @brief 获取系统时间戳
 * @details 获取系统运行时间戳，单位为毫秒
 * @param void
 * @return uint32_t 系统时间戳(ms)
 */
uint32_t Rte_GetTimestamp(void);

#endif /* RTE_INTERFACE_H */

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/