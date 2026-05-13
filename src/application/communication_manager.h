/**
 * @file communication_manager.h
 * @brief 通信管理模块头文件
 * @details CAN和LIN通信管理模块接口定义，直接使用MACL API
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.1.0
 */

#ifndef COMMUNICATION_MANAGER_H
#define COMMUNICATION_MANAGER_H

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "Std_Types.h"
#include "system_config.h"  /* 使用系统配置中的消息ID定义 */
#include "sensor_manager.h"
#include "actuator_controller.h"

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/**
 * @brief 通信状态枚举
 */
typedef enum
{
    COMM_STATE_UNINIT = 0U,     /**< 未初始化状态 */
    COMM_STATE_IDLE,            /**< 空闲状态 */
    COMM_STATE_TRANSMITTING,    /**< 发送状态 */
    COMM_STATE_RECEIVING,       /**< 接收状态 */
    COMM_STATE_ERROR            /**< 错误状态 */
} CommState_t;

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
 * @brief CAN通信初始化
 * @details 使用PE自动生成的CAN配置进行初始化
 * @return E_OK: 初始化成功, E_NOT_OK: 初始化失败
 */
Std_ReturnType CAN_Init(void);

/**
 * @brief LIN通信初始化
 * @details 使用PE自动生成的LIN配置进行初始化
 * @return E_OK: 初始化成功, E_NOT_OK: 初始化失败
 */
Std_ReturnType LIN_Init(void);

/**
 * @brief CAN通信主函数
 * @details 处理CAN消息发送和接收
 */
void CAN_MainFunction(void);

/**
 * @brief LIN通信主函数
 * @details 处理LIN调度表和消息传输
 */
void LIN_MainFunction(void);

/**
 * @brief LIN调度表处理
 * @details 按照调度表发送LIN帧
 */
void LIN_ProcessScheduleTable(void);

/**
 * @brief 获取CAN通信状态
 * @return CAN通信状态
 */
CommState_t CAN_GetState(void);

/**
 * @brief 获取LIN通信状态
 * @return LIN通信状态
 */
CommState_t LIN_GetState(void);

/**
 * @brief CAN回调函数
 * @details 处理CAN事件，遵循品智科技例程风格
 */
void CAN_Callback_Func(uint32_t instance, can_event_t event, uint32_t buffIdx, void *flexcanState);

/**
 * @brief LIN回调函数
 * @details 处理LIN事件
 */
void LIN_Callback_Func(uint32_t instance, lin_event_t event);

#endif /* COMMUNICATION_MANAGER_H */

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/