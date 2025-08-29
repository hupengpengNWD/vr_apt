/**
  ******************************************************************************
  * @file:    lib_pwm_hr_mgr.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#ifndef LIB_PWM_HR_MGR_H
#define LIB_PWM_HR_MGR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

// HRTIM PWM管理器状态
#define PWM_HR_MGR_STATE_UNINITIALIZED    0    // 未初始化状态
#define PWM_HR_MGR_STATE_INITIALIZED      1    // 已初始化状态
#define PWM_HR_MGR_STATE_RUNNING          2    // 运行状态
#define PWM_HR_MGR_STATE_STOPPED          3    // 停止状态
#define PWM_HR_MGR_STATE_ERROR            4    // 错误状态

// HRTIM PWM管理器ID
#define PWM_HR_MGR_0                      0
#define PWM_HR_MGR_1                      1
#define PWM_HR_MGR_2                      2
#define PWM_HR_MGR_3                      3
#define PWM_HR_MGR_4                      4
#define PWM_HR_MGR_5                      5
#define PWM_HR_MGR_SUM                    6

// HRTIM PWM操作函数指针类型定义（使用void*避免包含具体头文件）
typedef void (*PwmHrSetFrequencyFunc)(void* pwm_hr_ptr, uint32_t frequency);
typedef void (*PwmHrSetDutyCycleFunc)(void* pwm_hr_ptr, uint32_t duty_cycle);
typedef void (*PwmHrSetDeadTimeFunc)(void* pwm_hr_ptr, uint32_t dead_time_ns);
typedef void (*PwmHrStartFunc)(void* pwm_hr_ptr);
typedef void (*PwmHrStopFunc)(void* pwm_hr_ptr);
typedef void (*PwmHrEnableComplementaryFunc)(void* pwm_hr_ptr, bool enable);

// HRTIM PWM管理器结构体
typedef struct pwm_hr_manager {
    uint8_t id;                                    // 管理器ID
    uint8_t state;                                 // 管理器状态
    void* pwm_hr_ptr;                              // HRTIM PWM实例指针
    
    // HRTIM PWM操作函数指针
    PwmHrSetFrequencyFunc set_frequency;           // 设置频率
    PwmHrSetDutyCycleFunc set_duty_cycle;          // 设置占空比
    PwmHrSetDeadTimeFunc set_dead_time;            // 设置死区时间
    PwmHrStartFunc start;                           // 启动PWM
    PwmHrStopFunc stop;                             // 停止PWM
    PwmHrEnableComplementaryFunc enable_complementary; // 启用互补输出
    
    // PWM数据缓存
    uint32_t current_frequency;                     // 当前频率
    uint32_t current_duty_cycle;                    // 当前占空比
    uint32_t current_dead_time_ns;                  // 当前死区时间
    bool complementary_enabled;                     // 互补输出状态
} st_pwm_hr_manager, *st_pwm_hr_manager_ptr;

// HRTIM PWM管理器配置结构体
typedef struct {
    uint8_t id;                                    // 管理器ID
    void* pwm_hr_ptr;                              // HRTIM PWM实例指针
    PwmHrSetFrequencyFunc set_frequency;           // 设置频率函数
    PwmHrSetDutyCycleFunc set_duty_cycle;          // 设置占空比函数
    PwmHrSetDeadTimeFunc set_dead_time;            // 设置死区时间函数
    PwmHrStartFunc start;                           // 启动PWM函数
    PwmHrStopFunc stop;                             // 停止PWM函数
    PwmHrEnableComplementaryFunc enable_complementary; // 启用互补输出函数
} st_pwm_hr_manager_config;

// HRTIM PWM管理器函数声明
void lib_pwm_hr_mgr_configure(st_pwm_hr_manager_ptr pwm_hr_mgr, const st_pwm_hr_manager_config* config);
bool lib_pwm_hr_mgr_start_pwm(st_pwm_hr_manager_ptr pwm_hr_mgr);
bool lib_pwm_hr_mgr_stop_pwm(st_pwm_hr_manager_ptr pwm_hr_mgr);
bool lib_pwm_hr_mgr_set_frequency(st_pwm_hr_manager_ptr pwm_hr_mgr, uint32_t frequency);
bool lib_pwm_hr_mgr_set_duty_cycle(st_pwm_hr_manager_ptr pwm_hr_mgr, uint32_t duty_cycle);
bool lib_pwm_hr_mgr_set_dead_time(st_pwm_hr_manager_ptr pwm_hr_mgr, uint32_t dead_time_ns);
bool lib_pwm_hr_mgr_enable_complementary(st_pwm_hr_manager_ptr pwm_hr_mgr, bool enable);
uint32_t lib_pwm_hr_mgr_get_frequency(st_pwm_hr_manager_ptr pwm_hr_mgr);
uint32_t lib_pwm_hr_mgr_get_duty_cycle(st_pwm_hr_manager_ptr pwm_hr_mgr);
uint32_t lib_pwm_hr_mgr_get_dead_time(st_pwm_hr_manager_ptr pwm_hr_mgr);
bool lib_pwm_hr_mgr_is_running(st_pwm_hr_manager_ptr pwm_hr_mgr);
uint8_t lib_pwm_hr_mgr_get_state(st_pwm_hr_manager_ptr pwm_hr_mgr);

#ifdef __cplusplus
}
#endif

#endif /* LIB_PWM_HR_MGR_H */
