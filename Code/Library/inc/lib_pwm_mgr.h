/**
  ******************************************************************************
  * @file:    lib_pwm_mgr.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#ifndef LIB_PWM_MGR_H
#define LIB_PWM_MGR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

// 使用void*类型，完全避免类型依赖
// 应用层负责类型转换

/* PWM定时器ID常量定义 */
#define PWM_TIMER_0          0   // TIM1
#define PWM_TIMER_1          1   // TIM2
#define PWM_TIMER_2          2   // TIM3
#define PWM_TIMER_3          3   // TIM4
#define PWM_TIMER_4          4   // TIM5
#define PWM_TIMER_5          5   // TIM6
#define PWM_TIMER_6          6   // TIM7
#define PWM_TIMER_7          7   // TIM8
#define PWM_TIMER_SUM        8

/* PWM定时器状态常量定义 */
#define PWM_TIMER_STATE_UNINITIALIZED    0    // 未初始化状态
#define PWM_TIMER_STATE_INITIALIZED      1    // 已初始化状态
#define PWM_TIMER_STATE_RUNNING          2    // 运行状态
#define PWM_TIMER_STATE_STOPPED          3    // 停止状态
#define PWM_TIMER_STATE_ERROR            4    // 错误状态

/* PWM控制函数指针类型定义 */
typedef void (*PwmStartMainChannelFunc)(void*);
typedef void (*PwmStopMainChannelFunc)(void*);
typedef void (*PwmStartComplementaryChannelFunc)(void*);
typedef void (*PwmStopComplementaryChannelFunc)(void*);

/* PWM管理器结构体 - 包含函数指针 */
typedef struct {
    // 硬件控制函数指针
    PwmStartMainChannelFunc start_main_channel;
    PwmStopMainChannelFunc stop_main_channel;
    PwmStartComplementaryChannelFunc start_complementary_channel;
    PwmStopComplementaryChannelFunc stop_complementary_channel;
    
    // PWM通道指针 - 用于传递给控制函数
    void* pwm_channel;
    
    // PWM定时器配置结构
    struct {
        void* tim_instance;           // 定时器实例指针 (void* 避免依赖具体硬件)
        uint32_t frequency;           // 频率 (Hz)
        uint32_t prescaler;           // 预分频值
        uint32_t period;              // 周期值
        uint8_t state;                // 当前状态
        uint8_t ref_count;            // 引用计数
    } timers[8];                      // PWM定时器配置数组
    
    bool initialized;                 // 初始化标志
} st_pwm_mgr, *st_pwm_mgr_ptr;

/* 函数声明 */
void lib_pwm_mgr_init(void);
uint8_t lib_pwm_mgr_register_timer(void* tim_instance, uint32_t frequency);
bool lib_pwm_mgr_unregister_timer(uint8_t timer_id);
void* lib_pwm_mgr_get_handle(uint8_t timer_id);
bool lib_pwm_mgr_set_frequency(uint8_t timer_id, uint32_t frequency);
uint32_t lib_pwm_mgr_get_frequency(uint8_t timer_id);
bool lib_pwm_mgr_start(uint8_t timer_id);
bool lib_pwm_mgr_stop(uint8_t timer_id);
bool lib_pwm_mgr_is_initialized(uint8_t timer_id);

/* H桥电机控制专用函数 */
bool lib_pwm_mgr_start_forward(st_pwm_mgr_ptr pwm_mgr);
bool lib_pwm_mgr_start_backward(st_pwm_mgr_ptr pwm_mgr);
bool lib_pwm_mgr_stop_motor(st_pwm_mgr_ptr pwm_mgr);
bool lib_pwm_mgr_change_direction(st_pwm_mgr_ptr pwm_mgr, uint8_t new_direction);

/* PWM管理器配置函数 */
void lib_pwm_mgr_configure(st_pwm_mgr_ptr pwm_mgr);

#ifdef __cplusplus
}
#endif

#endif /* LIB_PWM_MGR_H */ 
