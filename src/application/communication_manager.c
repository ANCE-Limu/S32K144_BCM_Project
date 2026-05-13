/**
 * @file communication_manager.c
 * @brief 通信管理模块实现文件
 * @details 负责CAN和LIN总线通信管理，直接使用MACL API，遵循品智科技例程标准
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.1.0
 */

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "communication_manager.h"
#include "rte_interface.h"
#include "safety_monitor.h"
#include "system_config.h"
#include "Cpu.h"
#include "uart.h"
#include "FreeRTOS.h"
#include "task.h"

/* 直接使用MACL API，无需重复封装 */
#include "can_pal.h"
#include "lin_driver.h"

/* Generated Code Includes - 使用PE自动生成的配置 */
extern can_instance_t can_pal0_instance;
extern can_buff_config_t can_pal0_buffCfg_0;
extern can_buff_config_t can_pal0_buffCfg_1;
extern can_config_t can_pal0_Config0;
extern lin_user_config_t lin1_InitConfig0;
extern lin_state_t lin1_State;

/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/

/* CAN邮箱配置，遵循品智科技例程标准 */
#define RX_MAILBOX_CAN0  (0UL)
#define TX_MAILBOX_CAN0  (1UL)

/* LIN调度表配置 */
#define LIN_SCHEDULE_TABLE_SIZE         4U
#define LIN_SCHEDULE_SLOT_TIME_MS       20U

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

/* CAN通信状态 */
static CommState_t g_can_comm_state = COMM_STATE_IDLE;
static uint32_t g_can_tx_count = 0U;
static uint32_t g_can_rx_count = 0U;
static uint32_t g_can_error_count = 0U;

/* LIN通信状态 */
static CommState_t g_lin_comm_state = COMM_STATE_IDLE;
static uint8_t g_lin_schedule_index = 0U;
static uint32_t g_lin_tx_count = 0U;
static uint32_t g_lin_rx_count = 0U;

/* CAN消息缓冲区，使用MACL标准结构 */
static can_message_t g_can_tx_message;
static can_message_t g_can_rx_message;

/* LIN消息缓冲区 */
static uint8_t g_lin_tx_buffer[8];
static uint8_t g_lin_rx_buffer[8];

/* CAN中断标志，遵循品智科技例程风格 */
static volatile boolean g_can_rx_flag = FALSE;

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/
static void CAN_ProcessBCMStatusMessage(void);
static void CAN_ProcessSensorDataMessage(void);
static void LIN_ProcessScheduleTable(void);

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
 * @brief CAN通信初始化
 * @details 使用PE自动生成的CAN配置进行初始化
 */
Std_ReturnType CAN_Init(void)
{
    status_t status;
    
    /* 使用PE生成的CAN配置进行初始化 */
    status = CAN_Init(&can_pal0_instance, &can_pal0_Config0);
    if (status != STATUS_SUCCESS) {
        return E_NOT_OK;
    }
    
    /* 配置接收邮箱 */
    status = CAN_ConfigRxBuff(&can_pal0_instance, RX_MAILBOX_CAN0, &can_pal0_buffCfg_0, CAN_MSG_ID_ENGINE_STATUS);
    if (status != STATUS_SUCCESS) {
        return E_NOT_OK;
    }
    
    /* 配置发送邮箱 */
    status = CAN_ConfigTxBuff(&can_pal0_instance, TX_MAILBOX_CAN0, &can_pal0_buffCfg_1);
    if (status != STATUS_SUCCESS) {
        return E_NOT_OK;
    }
    
    /* 安装回调函数 */
    CAN_InstallEventCallback(&can_pal0_instance, &CAN_Callback_Func, (void*)0);
    
    g_can_comm_state = COMM_STATE_IDLE;
    
    u1_printf("CAN Communication Initialized\r\n");
    
    return E_OK;
}

/**
 * @brief LIN通信初始化
 * @details 使用PE自动生成的LIN配置进行初始化
 */
Std_ReturnType LIN_Init(void)
{
    status_t status;
    
    /* 使用PE生成的LIN配置进行初始化 */
    status = LIN_DRV_Init(INST_LIN1, &lin1_InitConfig0, &lin1_State);
    if (status != STATUS_SUCCESS) {
        return E_NOT_OK;
    }
    
    /* 安装回调函数 */
    LIN_DRV_InstallCallback(INST_LIN1, (lin_callback_t)LIN_Callback_Func);
    
    g_lin_comm_state = COMM_STATE_IDLE;
    
    u1_printf("LIN Communication Initialized\r\n");
    
    return E_OK;
}

/**
 * @brief CAN通信主函数
 * @details 处理CAN消息发送和接收
 */
void CAN_MainFunction(void)
{
    SensorData_t sensor_data;
    ActuatorState_t actuator_state;
    
    if (g_can_comm_state == COMM_STATE_IDLE) {
        /* 从RTE读取传感器数据并发送 */
        if (Rte_Read_SensorData(&sensor_data) == E_OK) {
            CAN_ProcessSensorDataMessage();
        }
        
        /* 从RTE读取执行器状态并发送 */
        if (Rte_Read_ActuatorState(&actuator_state) == E_OK) {
            CAN_ProcessBCMStatusMessage();
        }
        
        /* 处理接收到的CAN消息 */
        if (g_can_rx_flag) {
            g_can_rx_flag = FALSE;
            /* 处理接收到的消息 */
            u1_printf("CAN Message Received: ID=0x%X\r\n", g_can_rx_message.id);
            g_can_rx_count++;
        }
    }
}

/**
 * @brief LIN通信主函数
 * @details 处理LIN调度表和消息传输
 */
void LIN_MainFunction(void)
{
    if (g_lin_comm_state == COMM_STATE_IDLE) {
        LIN_ProcessScheduleTable();
    }
}

/**
 * @brief LIN调度表处理
 * @details 按照调度表发送LIN帧
 */
void LIN_ProcessScheduleTable(void)
{
    static uint32_t schedule_timer = 0;
    uint32_t current_time = xTaskGetTickCount();
    
    if ((current_time - schedule_timer) >= LIN_SCHEDULE_SLOT_TIME_MS) {
        schedule_timer = current_time;
        
        switch (g_lin_schedule_index) {
            case 0:
                /* 发送车窗控制帧 */
                LIN_DRV_MasterSendHeader(INST_LIN1, LIN_FRAME_ID_WINDOW_CTRL);
                break;
                
            case 1:
                /* 发送车门控制帧 */
                LIN_DRV_MasterSendHeader(INST_LIN1, LIN_FRAME_ID_DOOR_CTRL);
                break;
                
            case 2:
                /* 发送灯光控制帧 */
                LIN_DRV_MasterSendHeader(INST_LIN1, LIN_FRAME_ID_LIGHT_CTRL);
                break;
                
            case 3:
                /* 发送睡眠帧 */
                LIN_DRV_MasterSendHeader(INST_LIN1, LIN_FRAME_ID_SLEEP);
                break;
                
            default:
                g_lin_schedule_index = 0;
                break;
        }
        
        g_lin_schedule_index = (g_lin_schedule_index + 1) % LIN_SCHEDULE_TABLE_SIZE;
        g_lin_tx_count++;
    }
}

/**
 * @brief 获取CAN通信状态
 */
CommState_t CAN_GetState(void)
{
    return g_can_comm_state;
}

/**
 * @brief 获取LIN通信状态
 */
CommState_t LIN_GetState(void)
{
    return g_lin_comm_state;
}

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/**
 * @brief 处理BCM状态消息发送
 * @details 发送BCM状态到CAN总线
 */
static void CAN_ProcessBCMStatusMessage(void)
{
    ActuatorState_t actuator_state;
    
    if (Rte_Read_ActuatorState(&actuator_state) == E_OK) {
        /* 准备CAN消息 */
        g_can_tx_message.id = CAN_MSG_ID_BCM_STATUS;
        g_can_tx_message.length = 8;
        g_can_tx_message.data[0] = (uint8_t)actuator_state.headlight_state;
        g_can_tx_message.data[1] = (uint8_t)actuator_state.turn_signal_state;
        g_can_tx_message.data[2] = actuator_state.brake_light_state ? 1 : 0;
        g_can_tx_message.data[3] = (uint8_t)actuator_state.window_state;
        g_can_tx_message.data[4] = actuator_state.window_position;
        g_can_tx_message.data[5] = actuator_state.door_lock_state ? 1 : 0;
        g_can_tx_message.data[6] = 0; // 保留
        g_can_tx_message.data[7] = 0; // 保留
        
        /* 发送CAN消息 */
        if (CAN_Send(&can_pal0_instance, TX_MAILBOX_CAN0, &g_can_tx_message) == STATUS_SUCCESS) {
            g_can_tx_count++;
        } else {
            g_can_error_count++;
            Safety_ReportError(ERROR_CAN_SEND_FAILED);
        }
    }
}

/**
 * @brief 处理传感器数据消息发送
 * @details 发送传感器数据到CAN总线
 */
static void CAN_ProcessSensorDataMessage(void)
{
    SensorData_t sensor_data;
    
    if (Rte_Read_SensorData(&sensor_data) == E_OK) {
        /* 准备CAN消息 */
        g_can_tx_message.id = CAN_MSG_ID_SENSOR_DATA;
        g_can_tx_message.length = 8;
        g_can_tx_message.data[0] = (uint8_t)(sensor_data.battery_voltage_mv >> 8);
        g_can_tx_message.data[1] = (uint8_t)(sensor_data.battery_voltage_mv & 0xFF);
        g_can_tx_message.data[2] = (uint8_t)(sensor_data.ambient_light >> 8);
        g_can_tx_message.data[3] = (uint8_t)(sensor_data.ambient_light & 0xFF);
        g_can_tx_message.data[4] = (uint8_t)sensor_data.temperature_celsius;
        g_can_tx_message.data[5] = sensor_data.humidity_percent;
        g_can_tx_message.data[6] = (sensor_data.door_switch_status ? 1 : 0) |
                                   (sensor_data.window_switch_status ? 2 : 0) |
                                   (sensor_data.light_switch_status ? 4 : 0);
        g_can_tx_message.data[7] = 0; // 保留
        
        /* 发送CAN消息 */
        if (CAN_Send(&can_pal0_instance, TX_MAILBOX_CAN0, &g_can_tx_message) == STATUS_SUCCESS) {
            g_can_tx_count++;
        } else {
            g_can_error_count++;
            Safety_ReportError(ERROR_CAN_SEND_FAILED);
        }
    }
}

/*==================================================================================================
*                                    CALLBACK FUNCTIONS
==================================================================================================*/

/**
 * @brief CAN回调函数
 * @details 处理CAN事件，遵循品智科技例程风格
 */
void CAN_Callback_Func(uint32_t instance, can_event_t event, uint32_t buffIdx, void *flexcanState)
{
    (void)flexcanState;
    (void)instance;
    (void)buffIdx;
    
    switch(event) {
        case CAN_EVENT_RX_COMPLETE:
            /* 接收完成，启动下一次接收 */
            CAN_Receive(&can_pal0_instance, RX_MAILBOX_CAN0, &g_can_rx_message);
            g_can_rx_flag = TRUE;
            break;
            
        case CAN_EVENT_TX_COMPLETE:
            /* 发送完成 */
            break;
            
        default:
            g_can_error_count++;
            break;
    }
}

/**
 * @brief LIN回调函数
 * @details 处理LIN事件
 */
void LIN_Callback_Func(uint32_t instance, lin_event_t event)
{
    (void)instance;
    
    switch(event) {
        case LIN_TX_COMPLETED:
            g_lin_tx_count++;
            break;
            
        case LIN_RX_COMPLETED:
            g_lin_rx_count++;
            break;
            
        default:
            break;
    }
}

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/