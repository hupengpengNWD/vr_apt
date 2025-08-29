/**
  ******************************************************************************
  * @file:    drv_encoder.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 编码器驱动层头文件
  ******************************************************************************
  */

#ifndef DRV_ENCODER_H
#define DRV_ENCODER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "stm32g4xx_hal.h"

// 编码器通道数量
#define ENCODER_MAX_CHANNELS 4

// 编码器ID枚举
typedef enum {
    Encoder0 = 0,
    Encoder1,
    Encoder2,
    Encoder3,
    EncoderSum
} et_Encoder_id;

// 编码器引脚对枚举
typedef enum {
    ENCODER_PIN_PAIR_0 = 0,    // 第一对引脚
    ENCODER_PIN_PAIR_1,        // 第二对引脚
    ENCODER_PIN_PAIR_2,        // 第三对引脚
    ENCODER_PIN_PAIR_3,        // 第四对引脚
    ENCODER_PIN_PAIR_SUM       // 引脚对总数
} et_EncoderPinPair;

// 编码器状态枚举
typedef enum {
    ENCODER_STATE_STOPPED = 0,
    ENCODER_STATE_RUNNING
} et_EncoderState;

// 编码器方向枚举
typedef enum {
    ENCODER_DIRECTION_FORWARD = 0,
    ENCODER_DIRECTION_REVERSE
} et_EncoderDirection;

// 编码器溢出处理枚举
typedef enum {
    ENCODER_OVERFLOW_NONE = 0,
    ENCODER_OVERFLOW_POSITIVE,
    ENCODER_OVERFLOW_NEGATIVE
} et_EncoderOverflow;

// 编码器通道掩码
#define ENCODER_CH_MASK_CH1    0x01
#define ENCODER_CH_MASK_CH2    0x02
#define ENCODER_CH_MASK_CH1N   0x04
#define ENCODER_CH_MASK_CH2N   0x08

// 编码器错误码
typedef enum {
    ENCODER_ERROR_NONE = 0,              // 无错误
    ENCODER_ERROR_INVALID_TIMER,         // 无效定时器实例
    ENCODER_ERROR_INVALID_PIN_PAIR,      // 无效引脚对
    ENCODER_ERROR_INVALID_FREQUENCY,     // 无效频率值
    ENCODER_ERROR_INVALID_MOTOR_RPM,     // 无效电机转速值
    ENCODER_ERROR_INVALID_ENCODER_RESOLUTION, // 无效编码器分辨率
    ENCODER_ERROR_INVALID_PERIOD,        // 无效周期值
    ENCODER_ERROR_INVALID_FILTER,        // 无效滤波器值
    ENCODER_ERROR_GPIO_INIT_FAILED,      // GPIO初始化失败
    ENCODER_ERROR_TIMER_INIT_FAILED,     // 定时器初始化失败
    ENCODER_ERROR_PIN_CONFLICT           // 引脚冲突
} et_encoderError;

// 编码器错误详情
typedef struct {
    et_encoderError code;                // 错误码
    TIM_TypeDef* timer_instance;         // 相关定时器实例
    uint8_t pin_pair;                    // 相关引脚对
    const char* conflicting_module;      // 冲突模块
} st_encoderErrorDetail;

// 编码器引脚配置结构
typedef struct {
    GPIO_TypeDef* port;    // 端口
    uint16_t pin;          // 引脚
    uint32_t af;           // AF 值
} EncoderPinConfig;

// 编码器引脚集合结构
typedef struct {
    TIM_TypeDef* tim_instance; // 定时器实例
    EncoderPinConfig ch1;      // CH1 (TI1)
    EncoderPinConfig ch2;      // CH2 (TI2)
    uint32_t irq;              // 中断号
} EncoderPinSet;

// 编码器引脚映射结构
typedef struct {
    TIM_TypeDef* tim_instance; // 定时器实例
    EncoderPinSet sets[4];     // 每定时器支持最多4组引脚对
} EncoderPinMap;

// 定时器GPIO引脚对编号定义
// TIM1: PA8/PA9 (0), PE9/PE11 (1)
// TIM2: PA0/PA1 (0), PA5/PB3 (1), PA15/PD4 (2), PD3/PD4 (3)
// TIM3: PA6/PA7 (0), PB4/PB5 (1), PC6/PC7 (2), PE3/PE4 (3)
// TIM4: PB6/PB7 (0), PD12/PD13 (1)
// TIM5: PA0/PA1 (0), PH10/PH11 (1)
// TIM8: PC6/PC7 (0), PI5/PI6 (1)
// TIM20: PE2/PE3 (0), PF12/PF13 (1)

#pragma pack (1)

// 编码器结构体
typedef struct encoder {
    et_Encoder_id id;                    // 编码器ID
    TIM_HandleTypeDef* hw_ptr;          // 硬件定时器句柄
    
    // 编码器数据
    volatile uint32_t direction;         // 旋转方向
    volatile int32_t carry;              // 溢出计数
    volatile int32_t encoder_value;      // 编码器计数值
    volatile uint32_t last_count;        // 上次计数值（用于速度计算）
    volatile uint32_t speed;             // 速度（脉冲/秒）
    volatile et_EncoderState state;      // 编码器状态
    volatile et_EncoderOverflow overflow; // 溢出状态
    
    // 函数指针
    void (*encoder_get_value)(struct encoder*);           // 获取编码器值
    int32_t (*get_value_return)(struct encoder*);        // 获取编码器值（返回实际值）
    void (*get_speed)(struct encoder*);                   // 获取速度
    et_EncoderDirection (*get_direction)(struct encoder*); // 获取方向
    et_EncoderState (*get_state)(struct encoder*);        // 获取状态
    int (*start)(struct encoder*, uint32_t channel);      // 启动编码器
    int (*stop)(struct encoder*, uint32_t channel);       // 停止编码器
    void (*reset)(struct encoder*);                       // 重置编码器
    void (*initialize)(struct encoder*);                  // 初始化编码器
    void (*configure)(struct encoder*);                   // 配置编码器
} st_encoder, *st_encoder_ptr;

#pragma pack()

// 编码器创建函数
et_encoderError drv_encoder_create(st_encoder_ptr ptr, et_Encoder_id encoder_id);

// 编码器硬件初始化函数
// timer_instance: 定时器实例 (TIM1, TIM2, TIM3, TIM4, TIM5, TIM8, TIM20)
// pin_pair: 引脚对编号 (ENCODER_PIN_PAIR_0, ENCODER_PIN_PAIR_1, ENCODER_PIN_PAIR_2, ENCODER_PIN_PAIR_3)
// max_motor_rpm: 电机最大转速 (RPM)
// encoder_resolution: 编码器分辨率 (脉冲/转)
// period: 周期值
// filter: 输入滤波器
et_encoderError drv_encoder_hw_init(TIM_TypeDef* timer_instance, et_EncoderPinPair pin_pair, uint32_t max_motor_rpm, uint32_t encoder_resolution, uint32_t period, uint8_t filter);

// 获取编码器错误详情
st_encoderErrorDetail drv_encoder_get_last_error(void);

#ifdef __cplusplus
}
#endif

#endif /* DRV_ENCODER_H */
