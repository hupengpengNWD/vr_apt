/**
  ******************************************************************************
  * @file:    drv_pwm_ch.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#ifndef DRV_PWM_CH_H
#define DRV_PWM_CH_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32g4xx_hal.h"

/* PWM通道掩码定义 */
#define PWM_CH_MASK_CH1     (1 << 0)  // 通道1掩码
#define PWM_CH_MASK_CH2     (1 << 1)  // 通道2掩码
#define PWM_CH_MASK_CH3     (1 << 2)  // 通道3掩码
#define PWM_CH_MASK_CH4     (1 << 3)  // 通道4掩码
#define PWM_CH_MASK_CH1N    (1 << 4)  // 通道1N掩码（互补输出）
#define PWM_CH_MASK_CH2N    (1 << 5)  // 通道2N掩码（互补输出）
#define PWM_CH_MASK_CH3N    (1 << 6)  // 通道3N掩码（互补输出）
#define PWM_CH_MASK_CH4N    (1 << 7)  // 通道4N掩码（互补输出）

/* PWM 更新中断控制开关 */
#define PWM_ENABLE_UPDATE_INTERRUPT    0   // 0: 禁用更新中断, 1: 启用更新中断

/* 常用通道组合掩码 */
#define PWM_CH_MASK_CH1_CH2     (PWM_CH_MASK_CH1 | PWM_CH_MASK_CH2)
#define PWM_CH_MASK_CH1_CH2_CH3 (PWM_CH_MASK_CH1 | PWM_CH_MASK_CH2 | PWM_CH_MASK_CH3)
#define PWM_CH_MASK_ALL_CH      (PWM_CH_MASK_CH1 | PWM_CH_MASK_CH2 | PWM_CH_MASK_CH3 | PWM_CH_MASK_CH4)
#define PWM_CH_MASK_ALL         (0xFF)  // 所有通道（包括互补输出）
// 前向声明，避免直接依赖
typedef enum {
    PwmTimer0 = 0, // TIM1
    PwmTimer1,     // TIM2
    PwmTimer2,     // TIM3 
    PwmTimer3,     // TIM4
    PwmTimer4,     // TIM5
    PwmTimer5,     // TIM6
    PwmTimer6,     // TIM7
    PwmTimer7,     // TIM8
    PwmTimer8,     // TIM15
    PwmTimer9,     // TIM16
    PwmTimer10,    // TIM17
    PwmTimer11,    // TIM20
    PwmTimerSum = 12
} et_PwmTimer_id;

/* 引脚映射表结构 */
typedef struct {
    GPIO_TypeDef* port;    // 端口
    uint16_t pin;          // 引脚
    uint32_t af;           // AF 值
} PinConfig;

typedef struct {
    TIM_TypeDef* tim_instance; // 定时器实例
    PinConfig ch1;             // CH1
    PinConfig ch2;             // CH2
    PinConfig ch3;             // CH3
    PinConfig ch4;             // CH4
    PinConfig ch1n;            // CH1N
    PinConfig ch2n;            // CH2N
    PinConfig ch3n;            // CH3N
    PinConfig ch4n;            // CH4N
    uint32_t irq;              // 中断号
} PwmPinSet;

typedef struct {
    TIM_TypeDef* tim_instance; // 定时器实例
    PwmPinSet sets[2];         // 每定时器支持 2 组引脚
} PwmPinMap;

/* PWM通道ID */
typedef enum {
    PwmCh0 = 0,
    PwmCh1,
    PwmCh2,
    PwmCh3,
    PwmCh4,
    PwmCh5,
    PwmCh6,
    PwmCh7,
    PwmCh8,
    PwmCh9,
    PwmCh10,
    PwmCh11,
    PwmChSum = 12
} et_PwmCh_id;

/* PWM通道状态 */
typedef enum {
    PWM_CH_STATE_UNINITIALIZED = 0,
    PWM_CH_STATE_INITIALIZED,
    PWM_CH_STATE_RUNNING,
    PWM_CH_STATE_STOPPED,
    PWM_CH_STATE_ERROR
} et_pwm_ch_state;

/* PWM通道极性 */
typedef enum {
    PWM_CH_POLARITY_HIGH = 0,
    PWM_CH_POLARITY_LOW,
} et_pwm_ch_polarity;

/* PWM通道配置结构 */
typedef struct {
    et_PwmTimer_id timer_id;      // 关联的PWM定时器ID
    uint8_t channel;              // 通道号 (1-4)
    uint32_t duty_cycle;          // 占空比 (0-100%)
    et_pwm_ch_polarity polarity;  // 输出极性
    bool enable_complementary;    // 是否启用互补输出
    uint32_t dead_time;           // 死区时间 (µs)
    et_pwm_ch_state state;        // 当前状态
    uint8_t ref_count;            // 引用计数
} st_pwm_ch_config;

/* PWM通道结构 */
typedef struct pwm_channel {
    et_PwmCh_id ch_id;                    // 通道ID
    st_pwm_ch_config config;              // 通道配置
    TIM_HandleTypeDef* timer_handle;      // 定时器句柄指针
    
    // 回调函数指针
    void (*update_callback)(struct pwm_channel*, void*);  // 更新回调
    void (*error_callback)(struct pwm_channel*, uint32_t, void*);  // 错误回调
    void* callback_arg;                   // 回调参数
    
    // 硬件操作函数指针
    void (*set_duty_cycle)(struct pwm_channel*, uint32_t);
    void (*set_polarity)(struct pwm_channel*, et_pwm_ch_polarity);
    void (*set_dead_time)(struct pwm_channel*, uint32_t);
    void (*enable_complementary)(struct pwm_channel*, bool);
    void (*start)(struct pwm_channel*);
    void (*stop)(struct pwm_channel*);
    void (*configure)(struct pwm_channel*);
    
    // 获取器函数指针
    uint8_t (*get_id)(struct pwm_channel*);
    uint8_t (*get_channel)(struct pwm_channel*);
    uint32_t (*get_duty_cycle)(struct pwm_channel*);
    et_pwm_ch_state (*get_state)(struct pwm_channel*);
    
    struct pwm_channel* next;             // 链表指针
} st_pwm_channel, *st_pwm_channel_ptr;

/* 函数声明 */
et_PwmCh_id drv_pwm_ch_create(st_pwm_channel_ptr ptr, et_PwmTimer_id timer_id, uint8_t channel);
bool drv_pwm_ch_destroy(et_PwmCh_id ch_id);
st_pwm_channel_ptr drv_pwm_ch_get_instance(et_PwmCh_id ch_id);

/* PWM硬件初始化接口 */
et_PwmCh_id drv_pwm_hw_init(void* tim_instance, uint32_t frequency, uint8_t prescaler, uint32_t period, et_PwmTimer_id timer_id, uint8_t pin_set, uint8_t channels_mask);

/* PWM硬件初始化接口（向后兼容版本，初始化所有通道） */
et_PwmCh_id drv_pwm_hw_init_all_channels(void* tim_instance, uint32_t frequency, uint8_t prescaler, uint32_t period, et_PwmTimer_id timer_id, uint8_t pin_set);

/* 获取定时器句柄接口 */
void* drv_pwm_get_timer_handle(et_PwmTimer_id timer_id);

/* 获取GPIO配置接口 */
const PinConfig* drv_pwm_get_pin_config(et_PwmTimer_id timer_id, uint8_t pin_set, uint8_t channel);



/* 定时器更新中断回调分发（在 HAL_TIM_PeriodElapsedCallback 中调用） */
void drv_pwm_dispatch_timer_update(TIM_TypeDef* tim_instance);

/* 硬件操作函数实现 */
void drv_pwm_ch_set_duty_cycle_impl(st_pwm_channel_ptr ptr, uint32_t duty_cycle);
void drv_pwm_ch_set_polarity_impl(st_pwm_channel_ptr ptr, et_pwm_ch_polarity polarity);
void drv_pwm_ch_set_dead_time_impl(st_pwm_channel_ptr ptr, uint32_t dead_time);
void drv_pwm_ch_enable_complementary_impl(st_pwm_channel_ptr ptr, bool enable);
void drv_pwm_ch_start_impl(st_pwm_channel_ptr ptr);
void drv_pwm_ch_stop_impl(st_pwm_channel_ptr ptr);
void drv_pwm_ch_configure_impl(st_pwm_channel_ptr ptr);

/* 独立控制主通道和互补通道的函数 */
void drv_pwm_ch_start_main_channel_impl(st_pwm_channel_ptr ptr);
void drv_pwm_ch_stop_main_channel_impl(st_pwm_channel_ptr ptr);
void drv_pwm_ch_start_complementary_channel_impl(st_pwm_channel_ptr ptr);
void drv_pwm_ch_stop_complementary_channel_impl(st_pwm_channel_ptr ptr);

/* 获取器函数实现 */
uint8_t drv_pwm_ch_get_id_impl(st_pwm_channel_ptr ptr);
uint8_t drv_pwm_ch_get_channel_impl(st_pwm_channel_ptr ptr);
uint32_t drv_pwm_ch_get_duty_cycle_impl(st_pwm_channel_ptr ptr);
et_pwm_ch_state drv_pwm_ch_get_state_impl(st_pwm_channel_ptr ptr);

/* 回调函数注册 */
void drv_pwm_ch_register_update_callback_impl(st_pwm_channel_ptr ptr, 
                                              void (*cb)(st_pwm_channel_ptr, void*), 
                                              void* arg);
void drv_pwm_ch_register_error_callback_impl(st_pwm_channel_ptr ptr, 
                                             void (*cb)(st_pwm_channel_ptr, uint32_t, void*), 
                                             void* arg);

#ifdef __cplusplus
}
#endif

#endif /* DRV_PWM_CH_H */ 
