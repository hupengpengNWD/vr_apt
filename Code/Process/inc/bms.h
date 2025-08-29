/**
  ******************************************************************************
  * @file:    bms.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#ifndef BMS_H
#define BMS_H

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os.h"
#include "stm32g4xx_hal.h"

/* 功能开关宏定义 */
#define BMS_ENABLE_VOLTAGE_MONITOR     1   // 启用电压监控功能 (1:启用, 0:禁用)
#define BMS_ENABLE_CURRENT_MONITOR     1   // 启用电流监控功能 (1:启用, 0:禁用)
#define BMS_ENABLE_TEMPERATURE_MONITOR 0   // 启用温度监控功能 (1:启用, 0:禁用)
#define BMS_ENABLE_SOC_ESTIMATION      1   // 启用SOC估算功能 (1:启用, 0:禁用)
#define BMS_ENABLE_PROTECTION          1   // 启用保护功能 (1:启用, 0:禁用)

/* BMS配置参数 */
#define BMS_MAX_CELL_COUNT             16  // 最大电池单体数量
#define BMS_ADC_CHANNEL_COUNT          2   // ADC通道数量
#define BMS_SAMPLE_INTERVAL_MS         100 // 采样间隔（毫秒）
#define BMS_PROTECTION_CHECK_INTERVAL_MS 50 // 保护检查间隔（毫秒）

// BMS ADC配置
#define BMS_ADC_ID                    0    // 使用AdcTim0 (对应ADC1)
#define BMS_SAMPLE_FREQ_HZ            100  // 100Hz采样频率
#define BMS_CHANNEL_MASK              ((1 << BMS_ADC_VOLTAGE_CHANNEL) | (1 << BMS_ADC_CURRENT_CHANNEL))

#ifdef __cplusplus
extern "C" {
#endif

// BMS任务属性
extern osThreadId_t bms_taskHandle;
extern const osThreadAttr_t bms_task_attributes;

// BMS监控任务属性
extern osThreadId_t bms_monitor_taskHandle;
extern const osThreadAttr_t bms_monitor_task_attributes;

// ADC通道定义
#define BMS_ADC_VOLTAGE_CHANNEL    1   // ADC1通道1 - 电压监测
#define BMS_ADC_CURRENT_CHANNEL    2   // ADC1通道2 - 电流监测

// 电池状态枚举
typedef enum {
    BMS_STATE_NORMAL = 0,           // 正常状态
    BMS_STATE_WARNING,              // 警告状态
    BMS_STATE_CRITICAL,             // 严重状态
    BMS_STATE_FAULT,                // 故障状态
    BMS_STATE_EMERGENCY             // 紧急状态
} BmsState;

// 保护类型枚举
typedef enum {
    BMS_PROTECTION_NONE = 0,        // 无保护
    BMS_PROTECTION_OVERVOLTAGE,     // 过压保护
    BMS_PROTECTION_UNDERVOLTAGE,    // 欠压保护
    BMS_PROTECTION_OVERCURRENT,     // 过流保护
    BMS_PROTECTION_OVERTEMPERATURE, // 过温保护
    BMS_PROTECTION_SHORT_CIRCUIT    // 短路保护
} BmsProtectionType;

// 电池信息结构
typedef struct {
    uint8_t cell_id;                // 电池单体ID
    float voltage;                   // 电压值 (V)
    float temperature;               // 温度值 (°C)
    bool is_healthy;                 // 健康状态
    uint32_t error_count;           // 错误计数
} BatteryCell;

// BMS状态结构
typedef struct {
    BmsState state;                  // 当前状态
    float total_voltage;             // 总电压 (V)
    float current;                   // 电流 (A) - 正值充电，负值放电
    float temperature;               // 平均温度 (°C)
    float soc;                       // 荷电状态 (0-100%)
    float soh;                       // 健康状态 (0-100%)
    uint32_t cycle_count;            // 循环次数
    uint32_t runtime_hours;          // 运行时间（小时）
    uint32_t protection_flags;       // 保护标志位
    uint8_t cell_count;             // 电池单体数量
    BatteryCell cells[BMS_MAX_CELL_COUNT]; // 电池单体数组
} BmsStatus;



// BMS配置结构
typedef struct {
    float voltage_high_threshold;    // 电压上限阈值 (V)
    float voltage_low_threshold;     // 电压下限阈值 (V)
    float current_charge_threshold;  // 充电电流上限 (A)
    float current_discharge_threshold; // 放电电流上限 (A)
    float temperature_high_threshold; // 温度上限阈值 (°C)
    float temperature_low_threshold;  // 温度下限阈值 (°C)
    uint32_t protection_delay_ms;    // 保护延时 (毫秒)
    bool enable_auto_shutdown;       // 启用自动关机
    bool enable_cell_balancing;      // 启用单体均衡
} BmsConfig;

// BMS命令结构
typedef struct {
    uint8_t cmd_type;                // 命令类型
    uint8_t target_id;               // 目标ID
    float value;                     // 数值参数
    bool enable;                     // 使能状态
} BmsCommand;

// 命令类型定义
#define BMS_CMD_ENABLE_MONITORING    0x01  // 启用监控
#define BMS_CMD_DISABLE_MONITORING   0x02  // 禁用监控
#define BMS_CMD_SET_THRESHOLD        0x03  // 设置阈值
#define BMS_CMD_ENABLE_PROTECTION    0x04  // 启用保护
#define BMS_CMD_DISABLE_PROTECTION   0x05  // 禁用保护
#define BMS_CMD_RESET_PROTECTION     0x06  // 复位保护
#define BMS_CMD_START_BALANCING      0x07  // 开始均衡
#define BMS_CMD_STOP_BALANCING       0x08  // 停止均衡
#define BMS_CMD_CALIBRATE_ADC        0x09  // 校准ADC

// 任务句柄声明
extern osThreadId_t bms_taskHandle;
extern osThreadId_t bms_monitor_taskHandle;

// 日志等级变量（供com模块访问）
extern uint8_t bms_log_level;

/* BMS模块调试参数定义 */
// 参数ID定义 (0x70-0x8F 为BMS模块参数)
#define BMS_PARAM_ENABLE_MONITORING          0x70    // 启用监控 (0:禁用, 1:启用)
#define BMS_PARAM_VOLTAGE_HIGH_THRESHOLD     0x71   // 电压上限阈值 (V)
#define BMS_PARAM_VOLTAGE_LOW_THRESHOLD      0x72   // 电压下限阈值 (V)
#define BMS_PARAM_CURRENT_CHARGE_THRESHOLD   0x73   // 充电电流上限 (A)
#define BMS_PARAM_CURRENT_DISCHARGE_THRESHOLD 0x74  // 放电电流上限 (A)
#define BMS_PARAM_TEMPERATURE_HIGH_THRESHOLD 0x75   // 温度上限阈值 (°C)
#define BMS_PARAM_TEMPERATURE_LOW_THRESHOLD  0x76   // 温度下限阈值 (°C)
#define BMS_PARAM_ENABLE_PROTECTION          0x77   // 启用保护 (0:禁用, 1:启用)
#define BMS_PARAM_VOLTAGE_CALIBRATION_FACTOR 0x78  // 电压校准因子
#define BMS_PARAM_CURRENT_CALIBRATION_FACTOR 0x79  // 电流校准因子
#define BMS_PARAM_VOLTAGE_OFFSET             0x7A   // 电压偏移
#define BMS_PARAM_CURRENT_OFFSET             0x7B   // 电流偏移
#define BMS_PARAM_TOTAL_VOLTAGE              0x7C   // 总电压 (V) (只读)
#define BMS_PARAM_CURRENT                    0x7D   // 电流 (A) (只读)
#define BMS_PARAM_TEMPERATURE                0x7E   // 温度 (°C) (只读)
#define BMS_PARAM_SOC                        0x7F   // 荷电状态 (%) (只读)
#define BMS_PARAM_SOH                        0x80   // 健康状态 (%) (只读)
#define BMS_PARAM_STATE                      0x81   // BMS状态 (只读)
#define BMS_PARAM_PROTECTION_FLAGS           0x82   // 保护标志位 (只读)
#define BMS_PARAM_CELL_COUNT                 0x83   // 电池单体数量 (只读)
#define BMS_PARAM_CYCLE_COUNT                0x84   // 循环次数 (只读)
#define BMS_PARAM_RUNTIME_HOURS              0x85   // 运行时间 (只读)

// 函数声明
void bms_task_func(void *argument);
void bms_monitor_task_func(void *argument);
void bms_task_init(void);

// BMS控制接口函数
bool bms_send_command(BmsCommand* cmd);
bool bms_enable_monitoring(bool enable);
bool bms_enable_protection(bool enable);
bool bms_reset_protection(void);
bool bms_start_cell_balancing(void);
bool bms_stop_cell_balancing(void);
bool bms_calibrate_adc(void);

// BMS状态查询函数
BmsStatus* bms_get_status(void);
BmsConfig* bms_get_config(void);
bool bms_set_config(BmsConfig* config);
bool bms_is_monitoring_enabled(void);
bool bms_is_protection_enabled(void);
bool bms_is_cell_balancing_active(void);

// 电池信息查询函数
float bms_get_total_voltage(void);
float bms_get_current(void);
float bms_get_temperature(void);
float bms_get_soc(void);
float bms_get_soh(void);
uint32_t bms_get_cycle_count(void);
uint32_t bms_get_runtime_hours(void);
uint8_t bms_get_cell_count(void);
BatteryCell* bms_get_cell_info(uint8_t cell_id);

// 保护功能查询函数
uint32_t bms_get_protection_flags(void);
bool bms_is_protection_triggered(BmsProtectionType protection_type);
const char* bms_get_protection_string(BmsProtectionType protection_type);

// BMS模块参数回调函数声明
void bms_param_write_callback(uint8_t param_id, const void* value, uint8_t length, void* user_data);
void bms_param_read_callback(uint8_t param_id, void* value, uint8_t* length, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // BMS_H
