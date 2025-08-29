/**
  ******************************************************************************
  * @file:    encoder.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 编码器模块头文件
  ******************************************************************************
  */

#ifndef ENCODER_H
#define ENCODER_H

#ifdef __cplusplus
 extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os.h"

#include "drv_timer_countdown.h"
#include "drv_encoder.h"
#include "lib_encoder.h"

// 编码器数量定义
#define ENCODER_COUNT 1

// 编码器轴定义
typedef enum {
    ENCODER_AXIS_X = 0,
    ENCODER_AXIS_SUM
} EncoderAxis;

// 编码器状态结构体
typedef struct {
    uint8_t axis_id;           // 轴ID
    bool running;              // 运行状态
    int32_t position;          // 当前位置（脉冲数）
    float position_mm;         // 当前位置（毫米）
    uint8_t direction;         // 方向
    uint32_t total_pulses;     // 总脉冲数
} EncoderStatus;

// 编码器配置结构体
typedef struct {
    uint8_t axis_id;           // 轴ID
    float pulse_per_mm;        // 每毫米对应的脉冲数
    uint32_t max_position;     // 最大位置
    uint32_t min_position;     // 最小位置
    bool enable_limit_switch;  // 是否启用限位开关
} EncoderConfig;

// 编码器命令结构体
typedef struct {
    uint8_t cmd_type;          // 命令类型
    uint8_t axis_id;           // 轴ID
    uint32_t position;         // 位置值
    bool enable;               // 使能状态
} EncoderCommand;

// 编码器命令类型
typedef enum {
    ENCODER_CMD_START = 0,     // 启动编码器
    ENCODER_CMD_STOP,          // 停止编码器
    ENCODER_CMD_RESET,         // 重置编码器
    ENCODER_CMD_SET_POSITION,  // 设置位置
    ENCODER_CMD_GET_STATUS,    // 获取状态
    ENCODER_CMD_SUM
} EncoderCommandType;

// 编码器参数ID
typedef enum {
    ENCODER_PARAM_AXIS_X_POSITION = 0x40,  // 与com.c中注册的参数ID一致
    ENCODER_PARAM_AXIS_X_STATUS = 0x42,
    ENCODER_PARAM_SUM
} EncoderParamId;

// 编码器模块函数声明
void encoder_task_init(void);
void encoder_task_deinit(void);
bool encoder_start_axis(uint8_t axis_id);
bool encoder_stop_axis(uint8_t axis_id);
bool encoder_reset_axis(uint8_t axis_id);
bool encoder_set_position(uint8_t axis_id, int32_t position);
EncoderStatus* encoder_get_status(uint8_t axis_id);
bool encoder_update_data(uint8_t axis_id);

// 编码器参数管理函数
void encoder_param_manager_init(void);
bool encoder_param_manager_read_param(uint8_t param_id, void* value, uint8_t* length);
bool encoder_param_manager_write_param(uint8_t param_id, const void* value, uint8_t length);

#ifdef __cplusplus
}
#endif

#endif /* ENCODER_H */
