/**
  ******************************************************************************
  * @file:    bldc.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * BLDC电机控制任务头文件
  ******************************************************************************
  */

#ifndef BLDC_H
#define BLDC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os.h"

// BLDC电机数量定义
#define BLDC_COUNT 6

// BLDC电机状态枚举
typedef enum {
    BLDC_STATE_STOPPED = 0,
    BLDC_STATE_RUNNING,
    BLDC_STATE_FAULT
} BldcState;

// BLDC电机方向枚举
typedef enum {
    BLDC_DIRECTION_FORWARD = 0,
    BLDC_DIRECTION_REVERSE
} BldcDirection;

// BLDC电机状态结构体
typedef struct {
    uint8_t motor_id;           // 电机ID
    BldcState state;            // 运行状态
    BldcDirection direction;    // 旋转方向
    uint32_t speed;             // 转速 (RPM)
    uint32_t frequency;         // PWM频率 (Hz)
    uint32_t duty_cycle;        // 占空比 (0-100)
    uint32_t dead_time_ns;      // 死区时间 (纳秒)
    bool complementary_enabled; // 是否启用互补输出
} BldcStatus;

// BLDC电机配置结构体
typedef struct {
    uint8_t motor_id;           // 电机ID
    uint32_t max_speed;         // 最大转速 (RPM)
    uint32_t min_speed;         // 最小转速 (RPM)
    uint32_t max_frequency;     // 最大PWM频率 (Hz)
    uint32_t min_frequency;     // 最小PWM频率 (Hz)
    uint32_t max_dead_time_ns;  // 最大死区时间 (ns)
    uint32_t min_dead_time_ns;  // 最小死区时间 (ns)
} BldcConfig;

// BLDC电机命令结构体
typedef struct {
    uint8_t cmd_type;           // 命令类型
    uint8_t motor_id;           // 电机ID
    uint32_t speed;             // 目标转速
    uint32_t frequency;         // 目标频率
    uint32_t duty_cycle;        // 目标占空比
    uint32_t dead_time_ns;      // 目标死区时间
    BldcDirection direction;    // 目标方向
    bool enable;                // 使能状态
} BldcCommand;

// BLDC电机命令类型
typedef enum {
    BLDC_CMD_START = 0,         // 启动电机
    BLDC_CMD_STOP,              // 停止电机
    BLDC_CMD_SET_SPEED,         // 设置转速
    BLDC_CMD_SET_FREQUENCY,     // 设置频率
    BLDC_CMD_SET_DUTY_CYCLE,    // 设置占空比
    BLDC_CMD_SET_DEAD_TIME,     // 设置死区时间
    BLDC_CMD_SET_DIRECTION,     // 设置方向
    BLDC_CMD_GET_STATUS,        // 获取状态
    BLDC_CMD_SUM
} BldcCommandType;

// BLDC电机参数ID (与com.c中注册的参数ID一致)
typedef enum {
    BLDC_PARAM_MOTOR0_SPEED = 0x60,
    BLDC_PARAM_MOTOR0_FREQUENCY = 0x61,
    BLDC_PARAM_MOTOR0_DUTY_CYCLE = 0x62,
    BLDC_PARAM_MOTOR0_DEAD_TIME = 0x63,
    BLDC_PARAM_MOTOR0_DIRECTION = 0x64,
    BLDC_PARAM_MOTOR0_STATUS = 0x65,
    BLDC_PARAM_MOTOR1_SPEED = 0x66,
    BLDC_PARAM_MOTOR1_FREQUENCY = 0x67,
    BLDC_PARAM_MOTOR1_DUTY_CYCLE = 0x68,
    BLDC_PARAM_MOTOR1_DEAD_TIME = 0x69,
    BLDC_PARAM_MOTOR1_DIRECTION = 0x6A,
    BLDC_PARAM_MOTOR1_STATUS = 0x6B,
    BLDC_PARAM_MOTOR2_SPEED = 0x6C,
    BLDC_PARAM_MOTOR2_FREQUENCY = 0x6D,
    BLDC_PARAM_MOTOR2_DUTY_CYCLE = 0x6E,
    BLDC_PARAM_MOTOR2_DEAD_TIME = 0x6F,
    BLDC_PARAM_MOTOR2_DIRECTION = 0x70,
    BLDC_PARAM_MOTOR2_STATUS = 0x71,
    BLDC_PARAM_MOTOR3_SPEED = 0x72,
    BLDC_PARAM_MOTOR3_FREQUENCY = 0x73,
    BLDC_PARAM_MOTOR3_DUTY_CYCLE = 0x74,
    BLDC_PARAM_MOTOR3_DEAD_TIME = 0x75,
    BLDC_PARAM_MOTOR3_DIRECTION = 0x76,
    BLDC_PARAM_MOTOR3_STATUS = 0x77,
    BLDC_PARAM_MOTOR4_SPEED = 0x78,
    BLDC_PARAM_MOTOR4_FREQUENCY = 0x79,
    BLDC_PARAM_MOTOR4_DUTY_CYCLE = 0x7A,
    BLDC_PARAM_MOTOR4_DEAD_TIME = 0x7B,
    BLDC_PARAM_MOTOR4_DIRECTION = 0x7C,
    BLDC_PARAM_MOTOR4_STATUS = 0x7D,
    BLDC_PARAM_MOTOR5_SPEED = 0x7E,
    BLDC_PARAM_MOTOR5_FREQUENCY = 0x7F,
    BLDC_PARAM_MOTOR5_DUTY_CYCLE = 0x80,
    BLDC_PARAM_MOTOR5_DEAD_TIME = 0x81,
    BLDC_PARAM_MOTOR5_DIRECTION = 0x82,
    BLDC_PARAM_MOTOR5_STATUS = 0x83,
    BLDC_PARAM_SUM
} BldcParamId;

// BLDC电机模块函数声明
void bldc_task_init(void);
void bldc_task_deinit(void);
bool bldc_start_motor(uint8_t motor_id);
bool bldc_stop_motor(uint8_t motor_id);
bool bldc_set_speed(uint8_t motor_id, uint32_t speed);
bool bldc_set_frequency(uint8_t motor_id, uint32_t frequency);
bool bldc_set_duty_cycle(uint8_t motor_id, uint32_t duty_cycle);
bool bldc_set_dead_time(uint8_t motor_id, uint32_t dead_time_ns);
bool bldc_set_direction(uint8_t motor_id, BldcDirection direction);
BldcStatus* bldc_get_status(uint8_t motor_id);
bool bldc_update_status(uint8_t motor_id);

// BLDC电机参数管理函数
void bldc_param_manager_init(void);
bool bldc_param_manager_read_param(uint8_t param_id, void* value, uint8_t* length);
bool bldc_param_manager_write_param(uint8_t param_id, const void* value, uint8_t length);

#ifdef __cplusplus
}
#endif

#endif /* BLDC_H */
