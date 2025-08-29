/**
  ******************************************************************************
  * @file:    lib_pwm_mgr.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "lib_pwm_mgr.h"
#include <string.h>

/* 全局变量 */
static st_pwm_mgr pwm_manager = {0};

/* 系统时钟频率 (170MHz) */
#define SYSTEM_CLOCK_FREQ 170000000

/**
 * @brief 初始化PWM管理器
 */
void lib_pwm_mgr_init(void) {
    memset(&pwm_manager, 0, sizeof(pwm_manager));
    pwm_manager.initialized = true;
}

/**
 * @brief 注册PWM定时器
 * @param tim_instance 定时器实例指针 (void* 避免依赖具体硬件)
 * @param frequency 频率 (Hz)
 * @return PWM定时器ID，失败返回PwmTimerSum
 */
uint8_t lib_pwm_mgr_register_timer(void* tim_instance, uint32_t frequency) {
    if (!pwm_manager.initialized || tim_instance == NULL) {
        return PWM_TIMER_SUM;
    }
    
    // 查找空闲的PWM定时器ID
    for (uint8_t i = 0; i < PWM_TIMER_SUM; i++) {
        if (pwm_manager.timers[i].state == PWM_TIMER_STATE_UNINITIALIZED) {
            // 初始化PWM定时器配置
            pwm_manager.timers[i].tim_instance = tim_instance;
            pwm_manager.timers[i].frequency = frequency;
            pwm_manager.timers[i].state = PWM_TIMER_STATE_INITIALIZED;
            pwm_manager.timers[i].ref_count = 1;
            
            // 计算预分频和周期值
            uint32_t psc = (SYSTEM_CLOCK_FREQ / (frequency * 1000)) - 1;
            uint32_t arr = 999;  // 固定ARR值
            
            pwm_manager.timers[i].prescaler = psc;
            pwm_manager.timers[i].period = arr;
            
            return i;
        }
    }
    
    return PWM_TIMER_SUM;
}

/**
 * @brief 注销PWM定时器
 * @param timer_id PWM定时器ID
 * @return 是否成功
 */
bool lib_pwm_mgr_unregister_timer(uint8_t timer_id) {
    if (timer_id >= PWM_TIMER_SUM || !pwm_manager.initialized) {
        return false;
    }
    
    if (pwm_manager.timers[timer_id].state == PWM_TIMER_STATE_UNINITIALIZED) {
        return false;
    }
    
    pwm_manager.timers[timer_id].ref_count--;
    
    if (pwm_manager.timers[timer_id].ref_count == 0) {
        // 重置配置
        memset(&pwm_manager.timers[timer_id], 0, sizeof(pwm_manager.timers[timer_id]));
        pwm_manager.timers[timer_id].state = PWM_TIMER_STATE_UNINITIALIZED;
    }
    
    return true;
}

/**
 * @brief 获取PWM定时器句柄
 * @param timer_id PWM定时器ID
 * @return PWM定时器句柄指针 (void*)，失败返回NULL
 */
void* lib_pwm_mgr_get_handle(uint8_t timer_id) {
    if (timer_id >= PWM_TIMER_SUM || !pwm_manager.initialized) {
        return NULL;
    }
    
    if (pwm_manager.timers[timer_id].state == PWM_TIMER_STATE_UNINITIALIZED) {
        return NULL;
    }
    
    return pwm_manager.timers[timer_id].tim_instance;
}

/**
 * @brief 获取PWM定时器配置
 * @param timer_id PWM定时器ID
 * @return PWM定时器配置指针，失败返回NULL
 */
void* lib_pwm_mgr_get_config(uint8_t timer_id) {
    if (timer_id >= PWM_TIMER_SUM || !pwm_manager.initialized) {
        return NULL;
    }
    
    if (timer_id >= PWM_TIMER_SUM || !pwm_manager.initialized) {
        return NULL;
    }
    
    return &pwm_manager.timers[timer_id];
}

/**
 * @brief 设置PWM定时器频率
 * @param timer_id PWM定时器ID
 * @param frequency 新频率 (Hz)
 * @return 是否成功
 */
bool lib_pwm_mgr_set_frequency(uint8_t timer_id, uint32_t frequency) {
    if (timer_id >= PWM_TIMER_SUM || !pwm_manager.initialized) {
        return false;
    }
    
    if (pwm_manager.timers[timer_id].state == PWM_TIMER_STATE_UNINITIALIZED) {
        return false;
    }
    
    // 计算新的预分频值
    uint32_t psc = (SYSTEM_CLOCK_FREQ / (frequency * 1000)) - 1;
    uint32_t arr = 999;
    
    // 更新配置
    pwm_manager.timers[timer_id].frequency = frequency;
    pwm_manager.timers[timer_id].prescaler = psc;
    pwm_manager.timers[timer_id].period = arr;
    
    return true;
}

/**
 * @brief 获取PWM定时器频率
 * @param timer_id PWM定时器ID
 * @return 频率 (Hz)，失败返回0
 */
uint32_t lib_pwm_mgr_get_frequency(uint8_t timer_id) {
    if (timer_id >= PWM_TIMER_SUM || !pwm_manager.initialized) {
        return 0;
    }
    
    if (pwm_manager.timers[timer_id].state == PWM_TIMER_STATE_UNINITIALIZED) {
        return 0;
    }
    
    return pwm_manager.timers[timer_id].frequency;
}

/**
 * @brief 启动PWM定时器
 * @param timer_id PWM定时器ID
 * @return 是否成功
 */
bool lib_pwm_mgr_start(uint8_t timer_id) {
    if (timer_id >= PWM_TIMER_SUM || !pwm_manager.initialized) {
        return false;
    }
    
    if (pwm_manager.timers[timer_id].state == PWM_TIMER_STATE_UNINITIALIZED) {
        return false;
    }
    
    pwm_manager.timers[timer_id].state = PWM_TIMER_STATE_RUNNING;
    return true;
}

/**
 * @brief 停止PWM定时器
 * @param timer_id PWM定时器ID
 * @return 是否成功
 */
bool lib_pwm_mgr_stop(uint8_t timer_id) {
    if (timer_id >= PWM_TIMER_SUM || !pwm_manager.initialized) {
        return false;
    }
    
    if (pwm_manager.timers[timer_id].state == PWM_TIMER_STATE_UNINITIALIZED) {
        return false;
    }
    
    pwm_manager.timers[timer_id].state = PWM_TIMER_STATE_STOPPED;
    return true;
}

/**
 * @brief 检查PWM定时器是否已初始化
 * @param timer_id PWM定时器ID
 * @return 是否已初始化
 */
bool lib_pwm_mgr_is_initialized(uint8_t timer_id) {
    if (timer_id >= PWM_TIMER_SUM || !pwm_manager.initialized) {
        return false;
    }
    
    return (pwm_manager.timers[timer_id].state != PWM_TIMER_STATE_UNINITIALIZED);
}

/**
 * @brief 配置PWM管理器（设置函数指针）
 * @param pwm_mgr PWM管理器指针
 */
void lib_pwm_mgr_configure(st_pwm_mgr_ptr pwm_mgr) {
    if (!pwm_mgr) return;
    
    // 函数指针由应用层在初始化时配置
    // 这里只是初始化状态
    pwm_mgr->initialized = false;
    for (int i = 0; i < PWM_TIMER_SUM; i++) {
        pwm_mgr->timers[i].state = PWM_TIMER_STATE_UNINITIALIZED;
        pwm_mgr->timers[i].ref_count = 0;
    }
}

/**
 * @brief 启动电机正转（主通道输出，互补通道停止）
 * @param pwm_mgr PWM管理器指针
 * @return 是否成功
 */
bool lib_pwm_mgr_start_forward(st_pwm_mgr_ptr pwm_mgr) {
    if (!pwm_mgr || !pwm_mgr->start_main_channel || !pwm_mgr->stop_main_channel || 
        !pwm_mgr->start_complementary_channel || !pwm_mgr->stop_complementary_channel) {
        return false;
    }
    
    // 先关闭所有通道，确保安全
    pwm_mgr->stop_main_channel(pwm_mgr->pwm_channel);
    pwm_mgr->stop_complementary_channel(pwm_mgr->pwm_channel);
    
    // 然后启动主通道，保持互补通道关闭
    pwm_mgr->start_main_channel(pwm_mgr->pwm_channel);
    
    return true;
}

/**
 * @brief 启动电机反转（主通道停止，互补通道输出）
 * @param pwm_mgr PWM管理器指针
 * @return 是否成功
 */
bool lib_pwm_mgr_start_backward(st_pwm_mgr_ptr pwm_mgr) {
    if (!pwm_mgr || !pwm_mgr->start_main_channel || !pwm_mgr->stop_main_channel || 
        !pwm_mgr->start_complementary_channel || !pwm_mgr->stop_complementary_channel) {
        return false;
    }
    
    // 先关闭所有通道，确保安全
    pwm_mgr->stop_main_channel(pwm_mgr->pwm_channel);
    pwm_mgr->stop_complementary_channel(pwm_mgr->pwm_channel);
    
    // 然后启动互补通道，保持主通道关闭
    pwm_mgr->start_complementary_channel(pwm_mgr->pwm_channel);
    
    return true;
}

/**
 * @brief 停止电机（两个通道都停止）
 * @param pwm_mgr PWM管理器指针
 * @return 是否成功
 */
bool lib_pwm_mgr_stop_motor(st_pwm_mgr_ptr pwm_mgr) {
    if (!pwm_mgr || !pwm_mgr->stop_main_channel || !pwm_mgr->stop_complementary_channel) {
        return false;
    }
    
    // 通过配置的函数指针控制PWM通道
    pwm_mgr->stop_main_channel(pwm_mgr->pwm_channel);
    pwm_mgr->stop_complementary_channel(pwm_mgr->pwm_channel);
    
    return true;
}

/**
 * @brief 改变电机方向
 * @param pwm_mgr PWM管理器指针
 * @param new_direction 新方向
 * @return 是否成功
 */
bool lib_pwm_mgr_change_direction(st_pwm_mgr_ptr pwm_mgr, uint8_t new_direction) {
    if (!pwm_mgr) return false;
    
    // 先停止所有通道，确保安全
    lib_pwm_mgr_stop_motor(pwm_mgr);
    
    // 根据新方向控制通道
    if (new_direction == 1) {  // 正转
        return lib_pwm_mgr_start_forward(pwm_mgr);
    } else if (new_direction == 2) {  // 反转
        return lib_pwm_mgr_start_backward(pwm_mgr);
    } else {  // 停止
        return true;  // 已经停止了
    }
} 

/*---End of File----------------------------------------------------*/
