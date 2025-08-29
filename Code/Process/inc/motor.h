/**
  ******************************************************************************
  * @file:    
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os.h"
#include "stm32g4xx_hal.h"

/* 功能开关宏定义 */
#define MOTOR_ENABLE_SOFT_CONTROL    0   // 启用软启动/软停止功能 (1:启用, 0:禁用)
#define MOTOR_ENABLE_BRAKE           1   // 启用制动功能 (1:启用, 0:禁用)
#define MOTOR_ENABLE_MONITOR         0   // 启用状态监控功能 (1:启用, 0:禁用)
#define MOTOR_ENABLE_GPIO_PWM_CONTROL    1   // 启用GPIO控制PWM输出功能 (1:启用, 0:禁用)

#if MOTOR_ENABLE_GPIO_PWM_CONTROL
#include "lib_gpio_output.h"
#endif

/* 多PWM通道支持配置 */
#define MOTOR_MAX_COUNT 8               // 最大电机数量
#define PWM_MAX_CHANNELS 8              // 最大PWM通道数量
#define MOTOR_COUNT 2                   // 当前配置的电机数量
#define PWM_CHANNEL_COUNT 2             // 当前配置的PWM通道数量

#ifdef __cplusplus
extern "C" {
#endif

// 电机控制任务属性
extern osThreadId_t motor_taskHandle;
extern const osThreadAttr_t motor_task_attributes;

// 电机状态监控任务属性
extern osThreadId_t motor_monitor_taskHandle;
extern const osThreadAttr_t motor_monitor_task_attributes;

// 电机命令结构
typedef struct {
    uint8_t cmd_type;        // 命令类型
    uint8_t motor_id;        // 电机ID
    uint32_t duty_cycle;     // 占空比
    uint32_t frequency;      // 频率
    uint32_t dead_time;      // 死区时间 (µs)
    uint8_t polarity;        // 极性
    bool enable;             // 使能状态
    int32_t speed;           // 速度值
    uint8_t direction;       // 方向
} MotorCommand;

// 命令类型定义
#define MOTOR_CMD_SET_DUTY_CYCLE    0x01
#define MOTOR_CMD_SET_FREQUENCY     0x02
#define MOTOR_CMD_SET_POLARITY      0x03
#define MOTOR_CMD_START             0x04
#define MOTOR_CMD_STOP              0x05
#define MOTOR_CMD_SET_DEAD_TIME     0x06
#define MOTOR_CMD_ENABLE_COMPLEMENTARY 0x07
#define MOTOR_CMD_SET_SPEED         0x08
#define MOTOR_CMD_SET_DIRECTION     0x09

// 电机方向定义
#define MOTOR_DIRECTION_FORWARD     0x01
#define MOTOR_DIRECTION_BACKWARD    0x02
#define MOTOR_DIRECTION_STOP        0x00

// GPIO方向控制定义
#define MOTOR_GPIO_BRAKE           0x00    // 制动 (PE4=0,PE7=0 或 PE8=0,PE10=0)
#define MOTOR_GPIO_FORWARD         0x01    // 正转 (PE4=0,PE7=1 或 PE8=0,PE10=1)
#define MOTOR_GPIO_BACKWARD        0x02    // 反转 (PE4=1,PE7=0 或 PE8=1,PE10=0)
#define MOTOR_GPIO_BRAKE2          0x03    // 制动2 (PE4=1,PE7=1 或 PE8=1,PE10=1)

// 电机状态结构
typedef struct {
    uint8_t motor_id;
    uint32_t duty_cycle;
    uint32_t frequency;
    uint8_t polarity;
    bool running;
    uint32_t error_count;
    int32_t speed;
    uint8_t direction;
    uint32_t runtime_hours;      // 运行时间（小时）
    uint32_t total_revolutions;  // 总转数
} MotorStatus;

// 电机到PWM通道的映射配置
typedef struct {
    uint8_t motor_id;           // 电机ID
    uint8_t pwm_channel_id;     // 对应的PWM通道ID
    bool use_complementary;     // 是否使用互补输出
    uint8_t complementary_id;   // 互补通道ID（如果使用）
} MotorPwmMapping;

// 电机配置结构
typedef struct {
    uint8_t motor_id;
    uint32_t max_speed;          // 最大速度
    uint32_t min_speed;          // 最小速度
    uint32_t max_frequency;      // 最大频率
    uint32_t min_frequency;      // 最小频率
    uint32_t acceleration_time;  // 加速时间（ms）
    uint32_t deceleration_time;  // 减速时间（ms）
    bool enable_soft_start;      // 是否启用软启动
    bool enable_brake;           // 是否启用制动
} MotorConfig;

// 任务句柄声明
extern osThreadId_t motor_taskHandle;
extern osThreadId_t motor_monitor_taskHandle;

// 日志等级变量（供com模块访问）
extern uint8_t motor_log_level;

/* Motor模块调试参数定义 */
// 参数ID定义 (0x20-0x2F 为motor模块参数)
#define MOTOR_PARAM_MOTOR0_START_STOP      0x20    // 电机0启动/停止 (0:停止, 1:启动)
#define MOTOR_PARAM_MOTOR1_START_STOP      0x21    // 电机1启动/停止 (0:停止, 1:启动)
#define MOTOR_PARAM_MOTOR0_DIRECTION       0x22    // 电机0方向 (0:停止, 1:正转, 2:反转)
#define MOTOR_PARAM_MOTOR1_DIRECTION       0x23    // 电机1方向 (0:停止, 1:正转, 2:反转)
#define MOTOR_PARAM_MOTOR0_SPEED           0x24    // 电机0速度 (RPM)
#define MOTOR_PARAM_MOTOR1_SPEED           0x25    // 电机1速度 (RPM)
#define MOTOR_PARAM_PWM_FREQUENCY          0x26    // PWM频率 (Hz)
#define MOTOR_PARAM_PWM_DUTY_CYCLE         0x27    // PWM占空比 (0-100%)
#define MOTOR_PARAM_DEAD_TIME              0x28    // 死区时间 (µs)
#define MOTOR_PARAM_SOFT_START_TIME        0x29    // 软启动时间 (ms)
#define MOTOR_PARAM_EMERGENCY_STOP         0x2A    // 紧急停止 (1:触发紧急停止)
#define MOTOR_PARAM_MOTOR0_STATUS          0x2B    // 电机0状态 (只读)
#define MOTOR_PARAM_MOTOR1_STATUS          0x2C    // 电机1状态 (只读)
#define MOTOR_PARAM_MOTOR0_DUTY_CYCLE      0x2D    // 电机0占空比 (0-100%)
#define MOTOR_PARAM_MOTOR1_DUTY_CYCLE      0x2E    // 电机1占空比 (0-100%)

// 函数声明
void motor_task_func(void *argument);
void motor_monitor_task_func(void *argument);
void motor_task_init(void);


bool motor_send_command(MotorCommand* cmd);
MotorStatus* motor_get_status(uint8_t motor_id);
MotorConfig* motor_get_config(uint8_t motor_id);
bool motor_set_config(uint8_t motor_id, MotorConfig* config);
void motor_emergency_stop(void);
void motor_soft_start(uint8_t motor_id, uint32_t target_speed, uint32_t duration_ms);
void motor_soft_stop(uint8_t motor_id, uint32_t duration_ms);

// 电机控制接口函数
bool motor_set_speed(uint8_t motor_id, int32_t speed);
bool motor_set_direction(uint8_t motor_id, uint8_t direction);
bool motor_start(uint8_t motor_id);
bool motor_stop(uint8_t motor_id);
bool motor_brake(uint8_t motor_id);

// 电机状态查询函数
bool motor_is_running(uint8_t motor_id);
int32_t motor_get_current_speed(uint8_t motor_id);
uint8_t motor_get_current_direction(uint8_t motor_id);
uint32_t motor_get_runtime_hours(uint8_t motor_id);
uint32_t motor_get_total_revolutions(uint8_t motor_id);

// 电机错误处理函数
uint32_t motor_get_error_count(uint8_t motor_id);
void motor_clear_error(uint8_t motor_id);
const char* motor_get_error_string(uint32_t error_code);

// Motor模块参数回调函数声明
void motor_param_write_callback(uint8_t param_id, const void* value, uint8_t length, void* user_data);
void motor_param_read_callback(uint8_t param_id, void* value, uint8_t* length, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // MOTOR_H 
