/**
  ******************************************************************************
  * @file:    power.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#ifndef POWER_H
#define POWER_H

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os.h"
#include "stm32g4xx_hal.h"

/* 功能开关宏定义 */
#define POWER_ENABLE_VOLTAGE_MONITOR     1   // 启用电压监控功能 (1:启用, 0:禁用)
#define POWER_ENABLE_CURRENT_MONITOR     1   // 启用电流监控功能 (1:启用, 0:禁用)
#define POWER_ENABLE_TEMPERATURE_MONITOR 0   // 启用温度监控功能 (1:启用, 0:禁用)
#define POWER_ENABLE_EFFICIENCY_CALC     1   // 启用效率计算功能 (1:启用, 0:禁用)
#define POWER_ENABLE_PROTECTION          1   // 启用保护功能 (1:启用, 0:禁用)

/* POWER配置参数 */
#define POWER_MAX_CHANNEL_COUNT          2   // 最大通道数量（输入和输出）
#define POWER_ADC_CHANNEL_COUNT          4   // ADC通道数量
#define POWER_SAMPLE_INTERVAL_MS         100 // 采样间隔（毫秒）
#define POWER_PROTECTION_CHECK_INTERVAL_MS 50 // 保护检查间隔（毫秒）

#ifdef __cplusplus
extern "C" {
#endif

// POWER任务属性
extern osThreadId_t power_taskHandle;
extern const osThreadAttr_t power_task_attributes;

// POWER监控任务属性
extern osThreadId_t power_monitor_taskHandle;
extern const osThreadAttr_t power_monitor_task_attributes;

// ADC通道定义
#define POWER_ADC_VOLTAGE_IN_CHANNEL    0   // ADC2通道0 - 输入电压监测
#define POWER_ADC_CURRENT_CHANNEL       1   // ADC2通道1 - 输入电流监测
#define POWER_ADC_VOLTAGE_OUT_CHANNEL   2   // ADC2通道2 - 输出电压监测
#define POWER_ADC_CURRENT_OUT_CHANNEL   3   // ADC2通道3 - 输出电流监测

// 电源状态枚举
typedef enum {
    POWER_STATE_NORMAL = 0,           // 正常状态
    POWER_STATE_WARNING,              // 警告状态
    POWER_STATE_CRITICAL,             // 严重状态
    POWER_STATE_FAULT,                // 故障状态
    POWER_STATE_EMERGENCY             // 紧急状态
} PowerState;

// 保护类型枚举
typedef enum {
    POWER_PROTECTION_NONE = 0,        // 无保护
    POWER_PROTECTION_OVERVOLTAGE,     // 过压保护
    POWER_PROTECTION_UNDERVOLTAGE,    // 欠压保护
    POWER_PROTECTION_OVERCURRENT,     // 过流保护
    POWER_PROTECTION_OVERTEMPERATURE, // 过温保护
    POWER_PROTECTION_EFFICIENCY_LOW   // 效率过低保护
} PowerProtectionType;

// 电源通道信息
typedef struct {
    uint8_t channel_id;               // 通道ID
    bool is_healthy;                  // 健康状态
    uint32_t error_count;             // 错误计数
} PowerChannel;

// POWER状态结构
typedef struct {
    PowerState state;                 // 当前状态
    float input_voltage;              // 输入电压 (V)
    float input_current;              // 输入电流 (A)
    float input_power;                // 输入功率 (W)
    float output_voltage;             // 输出电压 (V)
    float output_current;             // 输出电流 (A)
    float output_power;               // 输出功率 (W)
    float total_efficiency;           // 总效率 (%)
    float temperature;                 // 温度 (°C)
    uint32_t runtime_hours;           // 运行时间（小时）
    uint32_t protection_flags;        // 保护标志位
    uint8_t channel_count;            // 通道数量
    PowerChannel channels[POWER_MAX_CHANNEL_COUNT]; // 通道数组
} PowerStatus;

// POWER配置结构
typedef struct {
    float input_voltage_high_threshold;   // 输入电压上限阈值 (V)
    float input_voltage_low_threshold;    // 输入电压下限阈值 (V)
    float input_current_high_threshold;   // 输入电流上限阈值 (A)
    float output_voltage_high_threshold;  // 输出电压上限阈值 (V)
    float output_voltage_low_threshold;   // 输出电压下限阈值 (V)
    float output_current_high_threshold;  // 输出电流上限阈值 (A)
    float temperature_high_threshold;     // 温度上限阈值 (°C)
    float efficiency_min_threshold;       // 最低效率阈值 (%)
    uint32_t protection_delay_ms;         // 保护延迟时间 (ms)
    bool enable_auto_shutdown;            // 启用自动关机
    bool enable_power_management;         // 启用电源管理
} PowerConfig;

// POWER命令结构
typedef struct {
    uint8_t cmd_type;                 // 命令类型
    bool enable;                      // 启用/禁用标志
    uint8_t mode;                     // 模式设置
    float value;                      // 数值参数
} PowerCommand;

// 命令类型定义
#define POWER_CMD_ENABLE_MONITORING    0x01 // 启用监控
#define POWER_CMD_DISABLE_MONITORING   0x02 // 禁用监控
#define POWER_CMD_ENABLE_PROTECTION    0x03 // 启用保护
#define POWER_CMD_DISABLE_PROTECTION   0x04 // 禁用保护
#define POWER_CMD_RESET_PROTECTION     0x05 // 重置保护
#define POWER_CMD_SET_POWER_MODE       0x06 // 设置电源模式
#define POWER_CMD_ENABLE_POWER_SAVE    0x07 // 启用省电模式
#define POWER_CMD_CALIBRATE_ADC        0x08 // 校准ADC

// 电源模式定义
#define POWER_MODE_NORMAL              0x00 // 正常模式
#define POWER_MODE_ECO                 0x01 // 经济模式
#define POWER_MODE_HIGH_PERFORMANCE    0x02 // 高性能模式
#define POWER_MODE_STANDBY             0x03 // 待机模式

// 函数声明
void power_task_func(void *argument);
void power_monitor_task_func(void *argument);
void power_task_init(void);

// POWER模块硬件初始化函数声明
bool power_hw_init(void);

// POWER控制接口函数
bool power_send_command(PowerCommand* cmd);
bool power_enable_monitoring(bool enable);
bool power_enable_protection(bool enable);
bool power_reset_protection(void);
bool power_set_power_mode(uint8_t mode);
bool power_enable_power_save(bool enable);
bool power_calibrate_adc(void);

// POWER状态查询函数
PowerStatus* power_get_status(void);
PowerConfig* power_get_config(void);
bool power_set_config(PowerConfig* config);

// POWER模块参数回调函数声明
bool power_param_write_callback(uint8_t param_id, void* value, uint32_t length);
bool power_param_read_callback(uint8_t param_id, void* value, uint32_t length);

#ifdef __cplusplus
}
#endif

#endif // POWER_H
