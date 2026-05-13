/**
 * @file sensor_manager.c
 * @brief 传感器管理模块实现
 * @details 负责传感器数据采集、处理和管理，遵循品智科技例程标准
 * @author 钟炫圳
 * @date 2024-12-19
 * @version 1.1.0
 */

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "sensor_manager.h"
#include "rte_interface.h"
#include "system_config.h"
#include "Cpu.h"
#include "uart.h"
#include "FreeRTOS.h"
#include "task.h"

/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/

/* ADC参考电压定义 */
#define ADC_VREFH       3.3f  // ADC参考电压上限，单位V
#define ADC_VREFL       0.0f  // ADC参考电压下限，单位V

/* 传感器阈值配置 */
#define BATTERY_VOLTAGE_MIN_MV          10000U  /* 电池电压最小值 10V */
#define BATTERY_VOLTAGE_MAX_MV          16000U  /* 电池电压最大值 16V */
#define TEMPERATURE_MIN_CELSIUS         -40     /* 温度最小值 -40°C */
#define TEMPERATURE_MAX_CELSIUS         85      /* 温度最大值 85°C */

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

/* 传感器数据缓存 */
static SensorData_t g_sensor_data_cache;

/* 传感器状态 */
static SensorManagerState_t g_sensor_manager_state = SENSOR_MANAGER_STATE_UNINIT;

/* ADC相关变量 */
static uint16_t adcRawValue;
static uint16_t adcMax = 4095U;  // 12位ADC最大值
static float adcValue;

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/
static float adc0_ch2_read(void);
static float adc0_ch3_read(void);
static Std_ReturnType Sensor_ValidateData(const SensorData_t* data);

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
 * @brief 传感器管理模块初始化
 * @details 初始化传感器相关配置，复用S32DS自动生成的ADC初始化
 */
Std_ReturnType Sensor_Init(void)
{
    /* ADC初始化由PE自动生成代码完成，这里只需要进行自动校准 */
    ADC_DRV_AutoCalibration(INST_ADCONV1);
    
    /* 初始化传感器数据结构 */
    g_sensor_data_cache.battery_voltage_mv = 0U;
    g_sensor_data_cache.ambient_light = 0U;
    g_sensor_data_cache.temperature_celsius = 0;
    g_sensor_data_cache.humidity_percent = 0U;
    g_sensor_data_cache.door_switch_status = FALSE;
    g_sensor_data_cache.window_switch_status = FALSE;
    g_sensor_data_cache.light_switch_status = FALSE;
    g_sensor_data_cache.timestamp = 0U;
    g_sensor_data_cache.validity = SENSOR_DATA_INVALID;
    
    /* 设置传感器管理器状态为已初始化 */
    g_sensor_manager_state = SENSOR_MANAGER_STATE_READY;
    
    u1_printf("Sensor Manager Initialized\r\n");
    
    return E_OK;
}

/**
 * @brief 传感器数据采集
 * @details 采集所有传感器数据并进行有效性检查
 */
Std_ReturnType Sensor_CollectData(SensorData_t* sensor_data)
{
    if (sensor_data == NULL) {
        return E_NOT_OK;
    }
    
    if (g_sensor_manager_state != SENSOR_MANAGER_STATE_READY) {
        return E_NOT_OK;
    }
    
    /* 读取ADC通道2 - 电池电压 */
    float voltage = adc0_ch2_read();
    g_sensor_data_cache.battery_voltage_mv = (uint16_t)(voltage * 1000.0f * 5.0f); // 假设分压比为1:5
    
    /* 读取ADC通道3 - 环境光强度 */
    float light = adc0_ch3_read();
    g_sensor_data_cache.ambient_light = (uint16_t)(light * 1000.0f);
    
    /* 模拟温度读取 - 基于ADC值计算 */
    g_sensor_data_cache.temperature_celsius = (sint8_t)((voltage - 0.5f) * 100.0f); // 简单的温度转换
    
    /* 模拟湿度读取 */
    g_sensor_data_cache.humidity_percent = (uint8_t)(light * 100.0f);
    
    /* 读取开关状态 - 使用品智科技的按键读取方式 */
    g_sensor_data_cache.door_switch_status = (PINS_DRV_ReadPins(PTC) >> 12) & 0x01;  // KEY1作为门开关
    g_sensor_data_cache.window_switch_status = (PINS_DRV_ReadPins(PTC) >> 13) & 0x01; // KEY2作为窗开关
    g_sensor_data_cache.light_switch_status = (PINS_DRV_ReadPins(PTB) >> 2) & 0x01;   // KEY3作为灯开关
    
    /* 更新时间戳 */
    g_sensor_data_cache.timestamp = xTaskGetTickCount();
    
    /* 数据有效性检查 */
    if (Sensor_ValidateData(&g_sensor_data_cache) == E_OK) {
        g_sensor_data_cache.validity = SENSOR_DATA_VALID;
        *sensor_data = g_sensor_data_cache;
        return E_OK;
    } else {
        g_sensor_data_cache.validity = SENSOR_DATA_INVALID;
        return E_NOT_OK;
    }
}

/**
 * @brief 获取传感器管理器状态
 */
SensorManagerState_t Sensor_GetState(void)
{
    return g_sensor_manager_state;
}

/**
 * @brief 传感器主函数
 * @details 传感器周期性处理函数，由任务调度器调用
 */
void Sensor_MainFunction(void)
{
    SensorData_t sensor_data;
    
    /* 采集传感器数据 */
    if (Sensor_CollectData(&sensor_data) == E_OK) {
        /* 通过RTE层共享传感器数据 */
        Rte_Write_SensorData(&sensor_data);
    }
}

/**
 * @brief 获取电池电压
 * @return uint16_t 电池电压(mV)
 */
uint16_t Sensor_GetBatteryVoltage(void)
{
    return g_sensor_data_cache.battery_voltage_mv;
}

/**
 * @brief 获取环境光强度
 * @return uint16_t 环境光强度
 */
uint16_t Sensor_GetAmbientLight(void)
{
    return g_sensor_data_cache.ambient_light;
}

/**
 * @brief 获取温度
 * @return sint8_t 温度(°C)
 */
sint8_t Sensor_GetTemperature(void)
{
    return g_sensor_data_cache.temperature_celsius;
}

/**
 * @brief 获取开关状态
 * @param[out] door_switch 车门开关状态
 * @param[out] window_switch 车窗开关状态
 * @param[out] light_switch 灯光开关状态
 * @return void
 */
void Sensor_GetSwitchStatus(boolean* door_switch, boolean* window_switch, boolean* light_switch)
{
    if (door_switch != NULL) {
        *door_switch = g_sensor_data_cache.door_switch_status;
    }
    
    if (window_switch != NULL) {
        *window_switch = g_sensor_data_cache.window_switch_status;
    }
    
    if (light_switch != NULL) {
        *light_switch = g_sensor_data_cache.light_switch_status;
    }
}

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/**
 * @brief ADC0通道2读取函数
 * @return ADC转换后的电压值，单位V
 * @details 遵循品智科技例程的ADC读取方式
 */
static float adc0_ch2_read(void)
{
    /* 配置ADC通道，选择通道2进行转换 */
    ADC_DRV_ConfigChan(INST_ADCONV1, 0U, &adConv1_ChnConfig0);
    /* 等待转换完成 */
    ADC_DRV_WaitConvDone(INST_ADCONV1);
    /* 读取ADC转换结果 */
    ADC_DRV_GetChanResult(INST_ADCONV1, 0U, &adcRawValue);
    /* 将原始值转换为电压值：(原始值/最大值)*(参考电压上限-参考电压下限) */
    adcValue = ((float) adcRawValue / adcMax) * (ADC_VREFH - ADC_VREFL);
    return adcValue;
}

/**
 * @brief ADC0通道3读取函数
 * @return ADC转换后的电压值，单位V
 * @details 遵循品智科技例程的ADC读取方式
 */
static float adc0_ch3_read(void)
{
    /* 配置ADC通道，选择通道3进行转换 */
    ADC_DRV_ConfigChan(INST_ADCONV1, 0U, &adConv1_ChnConfig1);
    /* 等待转换完成 */
    ADC_DRV_WaitConvDone(INST_ADCONV1);
    /* 读取ADC转换结果 */
    ADC_DRV_GetChanResult(INST_ADCONV1, 0U, &adcRawValue);
    /* 将原始值转换为电压值：(原始值/最大值)*(参考电压上限-参考电压下限) */
    adcValue = ((float) adcRawValue / adcMax) * (ADC_VREFH - ADC_VREFL);
    return adcValue;
}

/**
 * @brief 传感器数据有效性检查
 * @param data 传感器数据指针
 * @return E_OK: 数据有效, E_NOT_OK: 数据无效
 */
static Std_ReturnType Sensor_ValidateData(const SensorData_t* data)
{
    if (data == NULL) {
        return E_NOT_OK;
    }
    
    /* 检查电池电压范围 */
    if ((data->battery_voltage_mv < BATTERY_VOLTAGE_MIN_MV) || 
        (data->battery_voltage_mv > BATTERY_VOLTAGE_MAX_MV)) {
        return E_NOT_OK;
    }
    
    /* 检查温度范围 */
    if ((data->temperature_celsius < TEMPERATURE_MIN_CELSIUS) || 
        (data->temperature_celsius > TEMPERATURE_MAX_CELSIUS)) {
        return E_NOT_OK;
    }
    
    /* 检查湿度范围 */
    if (data->humidity_percent > 100U) {
        return E_NOT_OK;
    }
    
    return E_OK;
}

/*==================================================================================================
*                                        END OF FILE
==================================================================================================*/