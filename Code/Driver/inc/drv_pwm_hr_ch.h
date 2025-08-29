/**
  ******************************************************************************
  * @file:    drv_pwm_hr_ch.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * HRTIM高精度PWM通道驱动层头文件
  ******************************************************************************
  */

#ifndef DRV_PWM_HR_CH_H
#define DRV_PWM_HR_CH_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "stm32g4xx_hal.h"

// HRTIM PWM通道数量
#define PWM_HR_MAX_CHANNELS 12

// HRTIM定时器ID枚举
typedef enum {
    PWM_HR_TIMER_A = 0,
    PWM_HR_TIMER_B,
    PWM_HR_TIMER_C,
    PWM_HR_TIMER_D,
    PWM_HR_TIMER_E,
    PWM_HR_TIMER_F,
    PWM_HR_TIMER_SUM
} et_PwmHrTimer_id;

// HRTIM PWM通道掩码
#define PWM_HR_CH_MASK_CHA1    0x0001
#define PWM_HR_CH_MASK_CHA2    0x0002
#define PWM_HR_CH_MASK_CHB1    0x0004
#define PWM_HR_CH_MASK_CHB2    0x0008
#define PWM_HR_CH_MASK_CHC1    0x0010
#define PWM_HR_CH_MASK_CHC2    0x0020
#define PWM_HR_CH_MASK_CHD1    0x0040
#define PWM_HR_CH_MASK_CHD2    0x0080
#define PWM_HR_CH_MASK_CHE1    0x0100
#define PWM_HR_CH_MASK_CHE2    0x0200
#define PWM_HR_CH_MASK_CHF1    0x0400
#define PWM_HR_CH_MASK_CHF2    0x0800

// HRTIM引脚配置结构
typedef struct {
    GPIO_TypeDef* port;    // 端口
    uint16_t pin;          // 引脚
    uint32_t af;           // AF 值
} PwmHrPinConfig;

// HRTIM引脚集合结构
typedef struct {
    et_PwmHrTimer_id timer_id;  // 定时器ID
    PwmHrPinConfig ch1;         // CH1
    PwmHrPinConfig ch2;         // CH2
    uint32_t irq;               // 中断号
} PwmHrPinSet;

// HRTIM引脚映射结构
typedef struct {
    et_PwmHrTimer_id timer_id;  // 定时器ID
    PwmHrPinSet sets[1];        // 每个定时器只有1组引脚对
} PwmHrPinMap;

// HRTIM PWM通道结构体
typedef struct pwm_hr_channel {
    et_PwmHrTimer_id id;                    // 定时器ID
    HRTIM_HandleTypeDef* hw_ptr;            // 硬件HRTIM句柄
    
    // PWM配置
    uint32_t frequency;                      // PWM频率 (Hz)
    uint32_t period;                         // 周期值
    uint32_t duty_cycle;                     // 占空比 (0-100)
    uint32_t dead_time_ns;                   // 死区时间 (纳秒)
    
    // 通道掩码
    uint32_t channel_mask;                   // 启用的通道掩码
    
    // 函数指针
    void (*set_frequency)(struct pwm_hr_channel*, uint32_t);    // 设置频率
    void (*set_duty_cycle)(struct pwm_hr_channel*, uint32_t);  // 设置占空比
    void (*set_dead_time)(struct pwm_hr_channel*, uint32_t);   // 设置死区时间
    void (*start)(struct pwm_hr_channel*);                     // 启动PWM
    void (*stop)(struct pwm_hr_channel*);                      // 停止PWM
    void (*enable_complementary)(struct pwm_hr_channel*, bool); // 启用互补输出
} st_pwm_hr_channel, *st_pwm_hr_channel_ptr;

#pragma pack()

// HRTIM PWM通道创建函数
uint8_t drv_pwm_hr_ch_create(st_pwm_hr_channel_ptr ptr, et_PwmHrTimer_id timer_id);

// HRTIM PWM硬件初始化函数
uint8_t drv_pwm_hr_hw_init(void);

// HRTIM PWM通道配置函数
uint8_t drv_pwm_hr_ch_configure(st_pwm_hr_channel_ptr ptr, uint32_t frequency, uint32_t duty_cycle, uint32_t dead_time_ns);

#ifdef __cplusplus
}
#endif

#endif /* DRV_PWM_HR_CH_H */
