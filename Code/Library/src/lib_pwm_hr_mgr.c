/**
  ******************************************************************************
  * @file:    lib_pwm_hr_mgr.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "lib_pwm_hr_mgr.h"

/**
 * @brief 配置HRTIM PWM管理器
 * @param pwm_hr_mgr PWM管理器指针
 * @param config 配置结构体指针
 */
void lib_pwm_hr_mgr_configure(st_pwm_hr_manager_ptr pwm_hr_mgr, const st_pwm_hr_manager_config* config) {
    if (pwm_hr_mgr == NULL || config == NULL) return;
    
    // 复制配置
    pwm_hr_mgr->id = config->id;
    pwm_hr_mgr->pwm_hr_ptr = config->pwm_hr_ptr;
    pwm_hr_mgr->set_frequency = config->set_frequency;
    pwm_hr_mgr->set_duty_cycle = config->set_duty_cycle;
    pwm_hr_mgr->set_dead_time = config->set_dead_time;
    pwm_hr_mgr->start = config->start;
    pwm_hr_mgr->stop = config->stop;
    pwm_hr_mgr->enable_complementary = config->enable_complementary;
    
    // 初始化状态
    pwm_hr_mgr->state = PWM_HR_MGR_STATE_INITIALIZED;
    pwm_hr_mgr->current_frequency = 1000;      // 默认1kHz
    pwm_hr_mgr->current_duty_cycle = 50;       // 默认50%
    pwm_hr_mgr->current_dead_time_ns = 500;    // 默认500ns
    pwm_hr_mgr->complementary_enabled = true;  // 默认启用互补输出
}

/**
 * @brief 启动HRTIM PWM
 * @param pwm_hr_mgr PWM管理器指针
 * @return 操作结果
 */
bool lib_pwm_hr_mgr_start_pwm(st_pwm_hr_manager_ptr pwm_hr_mgr) {
    if (pwm_hr_mgr == NULL || pwm_hr_mgr->start == NULL) return false;
    
    // 启动PWM
    pwm_hr_mgr->start(pwm_hr_mgr->pwm_hr_ptr);
    
    // 更新状态
    pwm_hr_mgr->state = PWM_HR_MGR_STATE_RUNNING;
    
    return true;
}

/**
 * @brief 停止HRTIM PWM
 * @param pwm_hr_mgr PWM管理器指针
 * @return 操作结果
 */
bool lib_pwm_hr_mgr_stop_pwm(st_pwm_hr_manager_ptr pwm_hr_mgr) {
    if (pwm_hr_mgr == NULL || pwm_hr_mgr->stop == NULL) return false;
    
    // 停止PWM
    pwm_hr_mgr->stop(pwm_hr_mgr->pwm_hr_ptr);
    
    // 更新状态
    pwm_hr_mgr->state = PWM_HR_MGR_STATE_STOPPED;
    
    return true;
}

/**
 * @brief 设置HRTIM PWM频率
 * @param pwm_hr_mgr PWM管理器指针
 * @param frequency 频率值 (Hz)
 * @return 操作结果
 */
bool lib_pwm_hr_mgr_set_frequency(st_pwm_hr_manager_ptr pwm_hr_mgr, uint32_t frequency) {
    if (pwm_hr_mgr == NULL || pwm_hr_mgr->set_frequency == NULL) return false;
    
    // 验证频率范围
    if (frequency == 0 || frequency > 1000000) return false; // 最大1MHz
    
    // 设置频率
    pwm_hr_mgr->set_frequency(pwm_hr_mgr->pwm_hr_ptr, frequency);
    
    // 更新缓存
    pwm_hr_mgr->current_frequency = frequency;
    
    return true;
}

/**
 * @brief 设置HRTIM PWM占空比
 * @param pwm_hr_mgr PWM管理器指针
 * @param duty_cycle 占空比值 (0-100)
 * @return 操作结果
 */
bool lib_pwm_hr_mgr_set_duty_cycle(st_pwm_hr_manager_ptr pwm_hr_mgr, uint32_t duty_cycle) {
    if (pwm_hr_mgr == NULL || pwm_hr_mgr->set_duty_cycle == NULL) return false;
    
    // 验证占空比范围
    if (duty_cycle > 100) return false;
    
    // 设置占空比
    pwm_hr_mgr->set_duty_cycle(pwm_hr_mgr->pwm_hr_ptr, duty_cycle);
    
    // 更新缓存
    pwm_hr_mgr->current_duty_cycle = duty_cycle;
    
    return true;
}

/**
 * @brief 设置HRTIM PWM死区时间
 * @param pwm_hr_mgr PWM管理器指针
 * @param dead_time_ns 死区时间 (纳秒)
 * @return 操作结果
 */
bool lib_pwm_hr_mgr_set_dead_time(st_pwm_hr_manager_ptr pwm_hr_mgr, uint32_t dead_time_ns) {
    if (pwm_hr_mgr == NULL || pwm_hr_mgr->set_dead_time == NULL) return false;
    
    // 验证死区时间范围
    if (dead_time_ns > 1000000) return false; // 最大1ms
    
    // 设置死区时间
    pwm_hr_mgr->set_dead_time(pwm_hr_mgr->pwm_hr_ptr, dead_time_ns);
    
    // 更新缓存
    pwm_hr_mgr->current_dead_time_ns = dead_time_ns;
    
    return true;
}

/**
 * @brief 启用/禁用互补输出
 * @param pwm_hr_mgr PWM管理器指针
 * @param enable 是否启用
 * @return 操作结果
 */
bool lib_pwm_hr_mgr_enable_complementary(st_pwm_hr_manager_ptr pwm_hr_mgr, bool enable) {
    if (pwm_hr_mgr == NULL || pwm_hr_mgr->enable_complementary == NULL) return false;
    
    // 设置互补输出
    pwm_hr_mgr->enable_complementary(pwm_hr_mgr->pwm_hr_ptr, enable);
    
    // 更新缓存
    pwm_hr_mgr->complementary_enabled = enable;
    
    return true;
}

/**
 * @brief 获取当前频率
 * @param pwm_hr_mgr PWM管理器指针
 * @return 当前频率值 (Hz)
 */
uint32_t lib_pwm_hr_mgr_get_frequency(st_pwm_hr_manager_ptr pwm_hr_mgr) {
    if (pwm_hr_mgr == NULL) return 0;
    return pwm_hr_mgr->current_frequency;
}

/**
 * @brief 获取当前占空比
 * @param pwm_hr_mgr PWM管理器指针
 * @return 当前占空比值 (0-100)
 */
uint32_t lib_pwm_hr_mgr_get_duty_cycle(st_pwm_hr_manager_ptr pwm_hr_mgr) {
    if (pwm_hr_mgr == NULL) return 0;
    return pwm_hr_mgr->current_duty_cycle;
}

/**
 * @brief 获取当前死区时间
 * @param pwm_hr_mgr PWM管理器指针
 * @return 当前死区时间 (纳秒)
 */
uint32_t lib_pwm_hr_mgr_get_dead_time(st_pwm_hr_manager_ptr pwm_hr_mgr) {
    if (pwm_hr_mgr == NULL) return 0;
    return pwm_hr_mgr->current_dead_time_ns;
}

/**
 * @brief 检查PWM是否正在运行
 * @param pwm_hr_mgr PWM管理器指针
 * @return 是否正在运行
 */
bool lib_pwm_hr_mgr_is_running(st_pwm_hr_manager_ptr pwm_hr_mgr) {
    if (pwm_hr_mgr == NULL) return false;
    return (pwm_hr_mgr->state == PWM_HR_MGR_STATE_RUNNING);
}

/**
 * @brief 获取PWM管理器状态
 * @param pwm_hr_mgr PWM管理器指针
 * @return 当前状态
 */
uint8_t lib_pwm_hr_mgr_get_state(st_pwm_hr_manager_ptr pwm_hr_mgr) {
    if (pwm_hr_mgr == NULL) return PWM_HR_MGR_STATE_ERROR;
    return pwm_hr_mgr->state;
}
