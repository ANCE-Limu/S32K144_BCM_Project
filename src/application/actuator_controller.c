/**
 * @file actuator_controller.c
 * @brief 执行器控制模块实现
 * @details 负责车身执行器控制，遵循品智科技例程标准
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.1.0
 */

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "actuator_controller.h"
#include "rte_interface.h"
#include "safety_monitor.h"
#include "system_config.h"
#include "Cpu.h"
#include "uart.h"
#include "key.h"
#include "oled.h"

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

/* 执行器状态缓存 */
static ActuatorState_t g_actuator_state_cache;

/* 执行器控制器状态 */
static ActuatorControllerState_t g_actuator_controller_state = ACTUATOR_CONTROLLER_STATE_UNINIT;

/* 按键状态记录 */
static uint8_t g_last_key_state = 0;

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/
static void Actuator_ProcessKey1Press(void);
static void Actuator_ProcessKey2Press(void);
static void Actuator_ProcessKey3Press(void);
static void Actuator_UpdateLEDs(void);
static void Actuator_UpdateOLED(void);

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
 * @brief 执行器控制模块初始化
 * @details 初始化执行器状态和LED输出，遵循品智科技例程标准
 */
Std_ReturnType Actuator_Init(void)
{
    /* 初始化执行器状态结构 */
    g_actuator_state_cache.headlight_state = LIGHT_STATE_OFF;
    g_actuator_state_cache.turn_signal_state = TURN_SIGNAL_OFF;
    g_actuator_state_cache.brake_light_state = FALSE;
    g_actuator_state_cache.window_state = WINDOW_STATE_CLOSED;
    g_actuator_state_cache.window_position = 0U;
    g_actuator_state_cache.door_lock_state = FALSE;
    g_actuator_state_cache.relay1_state = FALSE;
    g_actuator_state_cache.relay2_state = FALSE;
    g_actuator_state_cache.last_update_time = 0U;
    
    /* 初始化所有LED为关闭状态 */
    LED1(0);  // 前照灯LED
    LED2(0);  // 转向灯LED
    LED3(0);  // 刹车灯LED
    LED4(0);  // 状态指示LED
    
    /* 设置执行器控制器状态为就绪 */
    g_actuator_controller_state = ACTUATOR_CONTROLLER_STATE_READY;
    
    u1_printf("Actuator Controller Initialized\r\n");
    
    return E_OK;
}

/**
 * @brief 处理按键输入
 * @details 处理按键输入并执行相应的执行器控制逻辑
 */
void Actuator_ProcessKeyInput(uint8_t key_state)
{
    if (g_actuator_controller_state != ACTUATOR_CONTROLLER_STATE_READY) {
        return;
    }
    
    /* 处理不同按键 */
    switch (key_state) {
        case BTN1_PRES:
            Actuator_ProcessKey1Press();
            break;
            
        case BTN2_PRES:
            Actuator_ProcessKey2Press();
            break;
            
        case BTN3_PRES:
            Actuator_ProcessKey3Press();
            break;
            
        default:
            /* 无按键按下，不处理 */
            break;
    }
    
    /* 更新执行器输出 */
    Actuator_UpdateLEDs();
    Actuator_UpdateOLED();
    
    /* 更新时间戳 */
    g_actuator_state_cache.last_update_time = xTaskGetTickCount();
    
    /* 通过RTE接口写入执行器状态 */
    RTE_Write_ActuatorState(&g_actuator_state_cache);
}

/**
 * @brief 处理传感器数据
 * @details 根据传感器数据自动控制执行器
 */
void Actuator_ProcessSensorData(const SensorData_t* sensor_data)
{
    if (sensor_data == NULL || g_actuator_controller_state != ACTUATOR_CONTROLLER_STATE_READY) {
        return;
    }
    
    /* 自动灯光控制 - 根据环境光强度 */
    if (g_actuator_state_cache.headlight_state == LIGHT_STATE_AUTO) {
        if (sensor_data->ambient_light < 500U) {  // 环境光较暗
            LED1(1);  // 打开前照灯
        } else {
            LED1(0);  // 关闭前照灯
        }
    }
    
    /* 根据车门开关状态控制车门锁 */
    if (sensor_data->door_switch_status) {
        g_actuator_state_cache.door_lock_state = FALSE;  // 车门打开时解锁
    }
    
    /* 更新时间戳 */
    g_actuator_state_cache.last_update_time = xTaskGetTickCount();
    
    /* 通过RTE接口写入执行器状态 */
    RTE_Write_ActuatorState(&g_actuator_state_cache);
}

/**
 * @brief 执行器主函数
 * @details 执行器控制的主要逻辑处理
 */
void Actuator_MainFunction(void)
{
    if (g_actuator_controller_state != ACTUATOR_CONTROLLER_STATE_READY) {
        return;
    }
    
    /* 处理转向灯闪烁逻辑 */
    static uint32_t turn_signal_timer = 0;
    uint32_t current_time = xTaskGetTickCount();
    
    if (g_actuator_state_cache.turn_signal_state != TURN_SIGNAL_OFF) {
        if ((current_time - turn_signal_timer) > 500) {  // 500ms闪烁周期
            turn_signal_timer = current_time;
            
            if (g_actuator_state_cache.turn_signal_state == TURN_SIGNAL_LEFT) {
                PINS_DRV_TogglePins(PTD, 1 << 15);  // LED2闪烁
            } else if (g_actuator_state_cache.turn_signal_state == TURN_SIGNAL_RIGHT) {
                PINS_DRV_TogglePins(PTD, 1 << 1);   // LED3闪烁
            } else if (g_actuator_state_cache.turn_signal_state == TURN_SIGNAL_HAZARD) {
                PINS_DRV_TogglePins(PTD, 1 << 15);  // LED2闪烁
                PINS_DRV_TogglePins(PTD, 1 << 1);   // LED3闪烁
            }
        }
    }
}

/**
 * @brief 获取执行器控制器状态
 */
ActuatorControllerState_t Actuator_GetState(void)
{
    return g_actuator_controller_state;
}

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/**
 * @brief 处理KEY1按下 - 前照灯控制
 * @details KEY1控制前照灯状态：OFF → ON → AUTO → OFF
 */
static void Actuator_ProcessKey1Press(void)
{
    switch (g_actuator_state_cache.headlight_state) {
        case LIGHT_STATE_OFF:
            g_actuator_state_cache.headlight_state = LIGHT_STATE_ON;
            u1_printf("Headlight ON\r\n");
            break;
            
        case LIGHT_STATE_ON:
            g_actuator_state_cache.headlight_state = LIGHT_STATE_AUTO;
            u1_printf("Headlight AUTO\r\n");
            break;
            
        case LIGHT_STATE_AUTO:
            g_actuator_state_cache.headlight_state = LIGHT_STATE_OFF;
            u1_printf("Headlight OFF\r\n");
            break;
            
        default:
            g_actuator_state_cache.headlight_state = LIGHT_STATE_OFF;
            break;
    }
}

/**
 * @brief 处理KEY2按下 - 转向灯控制
 * @details KEY2控制转向灯状态：OFF → LEFT → RIGHT → HAZARD → OFF
 */
static void Actuator_ProcessKey2Press(void)
{
    switch (g_actuator_state_cache.turn_signal_state) {
        case TURN_SIGNAL_OFF:
            g_actuator_state_cache.turn_signal_state = TURN_SIGNAL_LEFT;
            u1_printf("Turn Signal LEFT\r\n");
            break;
            
        case TURN_SIGNAL_LEFT:
            g_actuator_state_cache.turn_signal_state = TURN_SIGNAL_RIGHT;
            u1_printf("Turn Signal RIGHT\r\n");
            break;
            
        case TURN_SIGNAL_RIGHT:
            g_actuator_state_cache.turn_signal_state = TURN_SIGNAL_HAZARD;
            u1_printf("Turn Signal HAZARD\r\n");
            break;
            
        case TURN_SIGNAL_HAZARD:
            g_actuator_state_cache.turn_signal_state = TURN_SIGNAL_OFF;
            u1_printf("Turn Signal OFF\r\n");
            break;
            
        default:
            g_actuator_state_cache.turn_signal_state = TURN_SIGNAL_OFF;
            break;
    }
}

/**
 * @brief 处理KEY3按下 - 车窗控制
 * @details KEY3控制车窗状态：CLOSED → OPENING → OPEN → CLOSING → CLOSED
 */
static void Actuator_ProcessKey3Press(void)
{
    switch (g_actuator_state_cache.window_state) {
        case WINDOW_STATE_CLOSED:
            g_actuator_state_cache.window_state = WINDOW_STATE_OPENING;
            g_actuator_state_cache.window_position = 50U;  // 50%开启
            u1_printf("Window OPENING\r\n");
            break;
            
        case WINDOW_STATE_OPENING:
            g_actuator_state_cache.window_state = WINDOW_STATE_OPEN;
            g_actuator_state_cache.window_position = 100U;  // 100%开启
            u1_printf("Window OPEN\r\n");
            break;
            
        case WINDOW_STATE_OPEN:
            g_actuator_state_cache.window_state = WINDOW_STATE_CLOSING;
            g_actuator_state_cache.window_position = 50U;  // 50%开启
            u1_printf("Window CLOSING\r\n");
            break;
            
        case WINDOW_STATE_CLOSING:
            g_actuator_state_cache.window_state = WINDOW_STATE_CLOSED;
            g_actuator_state_cache.window_position = 0U;  // 0%开启
            u1_printf("Window CLOSED\r\n");
            break;
            
        default:
            g_actuator_state_cache.window_state = WINDOW_STATE_CLOSED;
            g_actuator_state_cache.window_position = 0U;
            break;
    }
}

/**
 * @brief 更新LED输出
 * @details 根据执行器状态更新LED显示
 */
static void Actuator_UpdateLEDs(void)
{
    /* 更新前照灯LED */
    if (g_actuator_state_cache.headlight_state == LIGHT_STATE_ON) {
        LED1(1);
    } else if (g_actuator_state_cache.headlight_state == LIGHT_STATE_OFF) {
        LED1(0);
    }
    /* AUTO模式的LED控制在ProcessSensorData中处理 */
    
    /* 刹车灯LED */
    if (g_actuator_state_cache.brake_light_state) {
        LED4(1);
    } else {
        LED4(0);
    }
    
    /* 转向灯LED在MainFunction中处理闪烁逻辑 */
}

/**
 * @brief 更新OLED显示
 * @details 在OLED上显示当前执行器状态
 */
static void Actuator_UpdateOLED(void)
{
    /* 显示前照灯状态 */
    switch (g_actuator_state_cache.headlight_state) {
        case LIGHT_STATE_OFF:
            OLED_ShowString(0, 2, (uint8_t*)"LIGHT: OFF ", 16, 0);
            break;
        case LIGHT_STATE_ON:
            OLED_ShowString(0, 2, (uint8_t*)"LIGHT: ON  ", 16, 0);
            break;
        case LIGHT_STATE_AUTO:
            OLED_ShowString(0, 2, (uint8_t*)"LIGHT: AUTO", 16, 0);
            break;
        default:
            break;
    }
    
    /* 显示转向灯状态 */
    switch (g_actuator_state_cache.turn_signal_state) {
        case TURN_SIGNAL_OFF:
            OLED_ShowString(0, 3, (uint8_t*)"TURN: OFF   ", 16, 0);
            break;
        case TURN_SIGNAL_LEFT:
            OLED_ShowString(0, 3, (uint8_t*)"TURN: LEFT  ", 16, 0);
            break;
        case TURN_SIGNAL_RIGHT:
            OLED_ShowString(0, 3, (uint8_t*)"TURN: RIGHT ", 16, 0);
            break;
        case TURN_SIGNAL_HAZARD:
            OLED_ShowString(0, 3, (uint8_t*)"TURN: HAZARD", 16, 0);
            break;
        default:
            break;
    }
    
    /* 显示车窗状态 */
    switch (g_actuator_state_cache.window_state) {
        case WINDOW_STATE_CLOSED:
            OLED_ShowString(0, 4, (uint8_t*)"WIN: CLOSED ", 16, 0);
            break;
        case WINDOW_STATE_OPEN:
            OLED_ShowString(0, 4, (uint8_t*)"WIN: OPEN   ", 16, 0);
            break;
        case WINDOW_STATE_OPENING:
            OLED_ShowString(0, 4, (uint8_t*)"WIN: OPENING", 16, 0);
            break;
        case WINDOW_STATE_CLOSING:
            OLED_ShowString(0, 4, (uint8_t*)"WIN: CLOSING", 16, 0);
            break;
        default:
            break;
    }
}

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/