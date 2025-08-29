/**
  ******************************************************************************
  * @file:    motor.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "motor.h"

#include "drv_pwm_ch.h"
#include "drv_timer_countdown.h"
#include "lib_pwm_mgr.h"
#if MOTOR_ENABLE_GPIO_PWM_CONTROL
#include "drv_gpio_output.h"
#endif
#include "lib_soft_timer.h"
#include "lib_uart_log.h"
#include "maintain.h"
#include "com.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "cmsis_os.h"
#include "stm32g4xx_hal.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// 电机控制任务属性
osThreadId_t motor_taskHandle;
const osThreadAttr_t motor_task_attributes = {
    .name = "motor_task",
    .priority = (osPriority_t) osPriorityNormal4,
    .stack_size = 256 * 4
};

// 电机状态监控任务属性
osThreadId_t motor_monitor_taskHandle;
const osThreadAttr_t motor_monitor_task_attributes = {
    .name = "motor_monitor_task",
    .priority = (osPriority_t) osPriorityNormal3,
    .stack_size = 256 * 2
};

// 电机模块日志实例
static st_uart_log motor_log_obj;

#if MOTOR_ENABLE_GPIO_PWM_CONTROL
// 电机方向控制GPIO实例
static st_gpio_output motor0_direction_gpio[2];  // PE4, PE7 - 控制电机0方向
static st_gpio_output motor1_direction_gpio[2];  // PE8, PE10 - 控制电机1方向
#endif

// 日志等级变量（供com模块访问）
uint8_t motor_log_level = LOG_LEVEL_NONE;

// 日志等级变化标志
static bool motor_log_level_changing = false;

/* Motor模块调试参数变量 */
uint32_t pwm_frequency = 1000;        // PWM频率
uint32_t dead_time = 100;             // 死区时间 (µs) - 设置为100µs作为合理的中间值
uint32_t soft_start_time = 1000;      // 软启动时间
uint8_t emergency_stop_trigger = 0;   // 紧急停止触发

// 全局变量
static st_pwm_channel pwm_channels[PWM_MAX_CHANNELS];  // PWM通道数组
static MotorPwmMapping motor_pwm_mapping[MOTOR_MAX_COUNT];  // 电机-PWM映射表
static uint8_t pwm_channel_count = 0;                 // 已创建的PWM通道数量
static uint8_t motor_count = 0;                       // 已配置的电机数量

// PWM管理器实例
static st_pwm_mgr pwm_mgr_instance;

static QueueHandle_t motor_command_queue;           // 电机命令队列
static SemaphoreHandle_t motor_status_sem;          // 电机状态信号量
static st_soft_time motor_status_timer;             // 电机状态检查定时器

// 电机状态数组
static MotorStatus motor_status[MOTOR_COUNT] = {0};
static MotorConfig motor_config[MOTOR_COUNT] = {0};

// 前向声明
static st_pwm_channel_ptr motor_get_pwm_channel(uint8_t motor_id);
static bool motor_is_complementary(uint8_t motor_id);
static bool motor_pwm_channels_init(void);
static void motor_pwm_ch_error_callback(st_pwm_channel_ptr ptr, uint32_t error, void* arg);
static void motor_set_gpio_direction(uint8_t motor_id, uint8_t direction);

#if MOTOR_ENABLE_SOFT_CONTROL
// 软启动/软停止状态
typedef struct {
    bool active;
    uint32_t start_time;
    uint32_t duration;
    int32_t start_speed;
    int32_t target_speed;
    uint8_t motor_id;
} SoftControlState;

static SoftControlState soft_control[MOTOR_COUNT] = {0};
#endif

// 错误码定义
typedef enum {
    MOTOR_ERROR_NONE = 0,
    MOTOR_ERROR_INVALID_MOTOR_ID,
    MOTOR_ERROR_INVALID_SPEED,
    MOTOR_ERROR_INVALID_FREQUENCY,
    MOTOR_ERROR_HARDWARE_ERROR,
    MOTOR_ERROR_OVERLOAD,
    MOTOR_ERROR_OVERTEMPERATURE,
    MOTOR_ERROR_COMMUNICATION_ERROR
} MotorError;

// 错误信息字符串
static const char* error_strings[] = {
    "No Error",
    "Invalid Motor ID",
    "Invalid Speed",
    "Invalid Frequency",
    "Hardware Error",
    "Overload",
    "Over Temperature",
    "Communication Error"
};

/**
 * @brief Motor模块日志等级写回调函数
 * @param param_id 参数ID
 * @param value 新值指针
 * @param length 值长度
 * @param user_data 用户数据（未使用）
 */
void motor_log_level_write_callback(uint8_t param_id, 
                                    const void* value, 
                                    uint8_t length, 
                                    void* user_data) {
                                        
    if (value && length == sizeof(uint8_t)) {
        uint8_t new_level = *((uint8_t*)value);
        // 安全地更新日志等级
        motor_log_level_changing = true;
        osDelay(5);  // 短暂延迟确保稳定
        lib_uart_log_set_level(&motor_log_obj, (log_level_t)new_level);
        osDelay(5);  // 额外延迟
        motor_log_level_changing = false;
    }
}

/**
 * @brief Motor模块参数写回调函数
 * @param param_id 参数ID
 * @param value 新值指针
 * @param length 值长度
 * @param user_data 用户数据（未使用）
 */
void motor_param_write_callback(uint8_t param_id, 
                               const void* value, 
                               uint8_t length, 
                               void* user_data) {
    if (!value) return;
    
    switch (param_id) {
        case MOTOR_PARAM_MOTOR0_START_STOP:
            if (length == sizeof(uint8_t)) {
                uint8_t start_stop = *((uint8_t*)value);
                if (start_stop) {
                    motor_start(0);
                } else {
                    motor_stop(0);
                }
                MODULE_LOG_INFO(&motor_log_obj, "Motor0 Start/Stop: %d", start_stop);
            }
            break;
            
        case MOTOR_PARAM_MOTOR1_START_STOP:
            if (length == sizeof(uint8_t)) {
                uint8_t start_stop = *((uint8_t*)value);
                if (start_stop) {
                    motor_start(1);
                } else {
                    motor_stop(1);
                }
                MODULE_LOG_INFO(&motor_log_obj, "Motor1 Start/Stop: %d", start_stop);
            }
            break;
            
        case MOTOR_PARAM_MOTOR0_DIRECTION:
            if (length == sizeof(uint8_t)) {
                uint8_t direction = *((uint8_t*)value);
                motor_set_direction(0, direction);
                MODULE_LOG_INFO(&motor_log_obj, "Motor0 Direction: %d", direction);
            }
            break;
            
        case MOTOR_PARAM_MOTOR1_DIRECTION:
            if (length == sizeof(uint8_t)) {
                uint8_t direction = *((uint8_t*)value);
                motor_set_direction(1, direction);
                MODULE_LOG_INFO(&motor_log_obj, "Motor1 Direction: %d", direction);
            }
            break;
            
        case MOTOR_PARAM_MOTOR0_SPEED:
            if (length == sizeof(int32_t)) {
                int32_t speed = *((int32_t*)value);
                motor_set_speed(0, speed);
                MODULE_LOG_INFO(&motor_log_obj, "Motor0 Speed: %ld RPM", (long)speed);
            }
            break;
            
        case MOTOR_PARAM_MOTOR1_SPEED:
            if (length == sizeof(int32_t)) {
                int32_t speed = *((int32_t*)value);
                motor_set_speed(1, speed);
                MODULE_LOG_INFO(&motor_log_obj, "Motor1 Speed: %ld RPM", (long)speed);
            }
            break;
            
        case MOTOR_PARAM_PWM_FREQUENCY:
            if (length == sizeof(uint32_t)) {
                pwm_frequency = *((uint32_t*)value);
                // TODO: 实现PWM频率设置
                MODULE_LOG_INFO(&motor_log_obj, "PWM Frequency: %lu Hz", (unsigned long)pwm_frequency);
            }
            break;
            
        case MOTOR_PARAM_PWM_DUTY_CYCLE:
            if (length == sizeof(uint32_t)) {
                uint32_t duty_cycle = *((uint32_t*)value);
                if (duty_cycle > 100) duty_cycle = 100;
                // 设置所有PWM通道的占空比（现在有两个通道）
                for (int i = 0; i < pwm_channel_count; i++) {
                    pwm_channels[i].set_duty_cycle(&pwm_channels[i], duty_cycle);
                }
                MODULE_LOG_INFO(&motor_log_obj, "PWM Duty Cycle: %lu%% (applied to %d channels)", (unsigned long)duty_cycle, pwm_channel_count);
            }
            break;
            
        case MOTOR_PARAM_DEAD_TIME:
            if (length == sizeof(uint32_t)) {
                dead_time = *((uint32_t*)value);
                // 设置第一个PWM通道的死区时间
                if (pwm_channel_count > 0) {
                    pwm_channels[0].set_dead_time(&pwm_channels[0], dead_time);
                }
                MODULE_LOG_INFO(&motor_log_obj, "Dead Time: %lu µs", (unsigned long)dead_time);
            }
            break;
            
        case MOTOR_PARAM_SOFT_START_TIME:
            if (length == sizeof(uint32_t)) {
                soft_start_time = *((uint32_t*)value);
                MODULE_LOG_INFO(&motor_log_obj, "Soft Start Time: %lu ms", (unsigned long)soft_start_time);
            }
            break;
            
        case MOTOR_PARAM_EMERGENCY_STOP:
            if (length == sizeof(uint8_t) && *((uint8_t*)value) == 1) {
                emergency_stop_trigger = 1;
                motor_emergency_stop();
                MODULE_LOG_WARN(&motor_log_obj, "Emergency Stop Triggered");
            }
            break;
            
        case MOTOR_PARAM_MOTOR0_DUTY_CYCLE:
            if (length == sizeof(uint32_t)) {
                uint32_t duty_cycle = *((uint32_t*)value);
                if (duty_cycle > 100) duty_cycle = 100;
                // 只设置电机0的占空比
                st_pwm_channel_ptr pwm = motor_get_pwm_channel(0);
                if (pwm) {
                    pwm->set_duty_cycle(pwm, duty_cycle);
                    motor_status[0].duty_cycle = duty_cycle;
                }
                MODULE_LOG_INFO(&motor_log_obj, "Motor0 Duty Cycle: %lu%%", (unsigned long)duty_cycle);
            }
            break;
            
        case MOTOR_PARAM_MOTOR1_DUTY_CYCLE:
            if (length == sizeof(uint32_t)) {
                uint32_t duty_cycle = *((uint32_t*)value);
                if (duty_cycle > 100) duty_cycle = 100;
                // 只设置电机1的占空比
                st_pwm_channel_ptr pwm = motor_get_pwm_channel(1);
                if (pwm) {
                    pwm->set_duty_cycle(pwm, duty_cycle);
                    motor_status[1].duty_cycle = duty_cycle;
                }
                MODULE_LOG_INFO(&motor_log_obj, "Motor1 Duty Cycle: %lu%%", (unsigned long)duty_cycle);
            }
            break;
    }
}

/**
 * @brief Motor模块参数读回调函数
 * @param param_id 参数ID
 * @param value 值指针
 * @param length 值长度
 * @param user_data 用户数据（未使用）
 */
void motor_param_read_callback(uint8_t param_id, 
                              void* value, 
                              uint8_t* length, 
                              void* user_data) {
    if (!value) return;
    
    switch (param_id) {
        case MOTOR_PARAM_MOTOR0_START_STOP:
            *((uint8_t*)value) = motor_status[0].running ? 1 : 0;
            *length = sizeof(uint8_t);
            break;
            
        case MOTOR_PARAM_MOTOR1_START_STOP:
            *((uint8_t*)value) = motor_status[1].running ? 1 : 0;
            *length = sizeof(uint8_t);
            break;
            
        case MOTOR_PARAM_MOTOR0_DIRECTION:
            *((uint8_t*)value) = motor_status[0].direction;
            *length = sizeof(uint8_t);
            break;
            
        case MOTOR_PARAM_MOTOR1_DIRECTION:
            *((uint8_t*)value) = motor_status[1].direction;
            *length = sizeof(uint8_t);
            break;
            
        case MOTOR_PARAM_MOTOR0_SPEED:
            *((int32_t*)value) = motor_status[0].speed;
            *length = sizeof(int32_t);
            break;
            
        case MOTOR_PARAM_MOTOR1_SPEED:
            *((int32_t*)value) = motor_status[1].speed;
            *length = sizeof(uint8_t);
            break;
            
        case MOTOR_PARAM_PWM_FREQUENCY:
            *((uint32_t*)value) = pwm_frequency;
            *length = sizeof(uint32_t);
            break;
            
        case MOTOR_PARAM_PWM_DUTY_CYCLE:
            {
                // 返回实际的PWM占空比
                // 获取第一个PWM通道的占空比（作为参考值）
                uint32_t actual_duty = 0;
                if (pwm_channel_count > 0) {
                    actual_duty = pwm_channels[0].config.duty_cycle;
                }
                *((uint32_t*)value) = actual_duty;
                *length = sizeof(uint32_t);
            }
            break;
            
        case MOTOR_PARAM_DEAD_TIME:
            *((uint32_t*)value) = dead_time;
            *length = sizeof(uint32_t);
            break;
            
        case MOTOR_PARAM_SOFT_START_TIME:
            *((uint32_t*)value) = soft_start_time;
            *length = sizeof(uint32_t);
            break;
            
        case MOTOR_PARAM_MOTOR0_STATUS:
            {
                uint32_t status = 0;
                status |= (motor_status[0].running ? 1 : 0);
                status |= (motor_status[0].direction << 1);
                status |= (motor_status[0].speed << 8);
                status |= (motor_status[0].error_count << 24);
                *((uint32_t*)value) = status;
                *length = sizeof(uint32_t);
            }
            break;
            
        case MOTOR_PARAM_MOTOR1_STATUS:
            {
                uint32_t status = 0;
                status |= (motor_status[1].running ? 1 : 0);
                status |= (motor_status[1].direction << 1);
                status |= (motor_status[1].speed << 8);
                status |= (motor_status[1].error_count << 24);
                *((uint32_t*)value) = status;
                *length = sizeof(uint32_t);
            }
            break;
            
        case MOTOR_PARAM_MOTOR0_DUTY_CYCLE:
            *((uint32_t*)value) = motor_status[0].duty_cycle;
            *length = sizeof(uint32_t);
            break;
            
        case MOTOR_PARAM_MOTOR1_DUTY_CYCLE:
            *((uint32_t*)value) = motor_status[1].duty_cycle;
            *length = sizeof(uint32_t);
            break;
    }
}


/**
 * @brief PWM通道更新回调函数
 * @details 处理PWM通道的更新事件，更新电机状态信息
 * 
 * @param ptr PWM通道指针
 * @param arg 用户自定义参数指针，指向电机ID (uint8_t*)
 */
#if PWM_ENABLE_UPDATE_INTERRUPT
static void motor_pwm_ch_update_callback(st_pwm_channel_ptr ptr, void* arg) {
    uint8_t motor_id = *(uint8_t*)arg;
    
    if (ptr) {
        motor_status[motor_id].duty_cycle = ptr->get_duty_cycle(ptr);
        motor_status[motor_id].running = (ptr->get_state(ptr) == PWM_CH_STATE_RUNNING);
        motor_status[motor_id].error_count = 0;
        
        // 更新运行时间和转数
        motor_status[motor_id].runtime_hours += 1; // 简化计算
        motor_status[motor_id].total_revolutions += (motor_status[motor_id].frequency / 60); // 简化计算
    }
}
#endif

/**
 * @brief PWM通道错误回调函数
 * @details 处理PWM通道的错误事件，更新电机错误状态并记录日志
 * 
 * @param ptr PWM通道指针
 * @param error 错误代码
 * @param arg 用户自定义参数指针，指向电机ID (uint8_t*)
 */
static void motor_pwm_ch_error_callback(st_pwm_channel_ptr ptr, uint32_t error, void* arg) {
    uint8_t motor_id = *(uint8_t*)arg;
    
    motor_status[motor_id].error_count++;
    
    // 检查当前日志等级，避免在日志等级变化时频繁输出
    if (motor_log_level > LOG_LEVEL_NONE && !motor_log_level_changing) {
        MODULE_LOG_ERROR_FROM_ISR(&motor_log_obj, "Motor %d PWM Channel Error: %lu", motor_id, (unsigned long)error);
    }
}

/**
 * @brief 电机状态检查定时器回调函数
 * @details 处理电机状态检查定时器的超时事件，触发电机状态监控任务
 * 
 * @param arg 用户自定义参数指针 (当前未使用，为NULL)
 */
static void motor_status_check_callback(void* arg) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(motor_status_sem, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/**
 * @brief 获取指定电机的PWM通道
 * @param motor_id 电机ID
 * @return st_pwm_channel_ptr PWM通道指针，失败返回NULL
 */
static st_pwm_channel_ptr motor_get_pwm_channel(uint8_t motor_id) {
    if (motor_id >= motor_count) {
        return NULL;
    }
    
    uint8_t pwm_ch_id = motor_pwm_mapping[motor_id].pwm_channel_id;
    if (pwm_ch_id >= pwm_channel_count) {
        return NULL;
    }
    
    return &pwm_channels[pwm_ch_id];
}

/**
 * @brief 检查电机是否使用互补输出
 * @param motor_id 电机ID
 * @return bool 是否使用互补输出
 */
static bool motor_is_complementary(uint8_t motor_id) {
    if (motor_id >= motor_count) {
        return false;
    }
    return motor_pwm_mapping[motor_id].use_complementary;
}

/**
 * @brief 初始化电机PWM通道
 * @return bool 初始化是否成功
 */
static bool motor_pwm_channels_init(void) {
    // 静态变量用于回调函数参数
    static uint8_t motor_id_args[MOTOR_COUNT] = {0};
    
    // 配置电机到PWM通道的映射
    // 电机0：TIM15 CH1 (PF9) - 主通道
    motor_pwm_mapping[0].motor_id = 0;
    motor_pwm_mapping[0].pwm_channel_id = 0;
    motor_pwm_mapping[0].use_complementary = false;  
    motor_pwm_mapping[0].complementary_id = 0;
    
    // 电机1：TIM15 CH2 (PF10) - 主通道
    motor_pwm_mapping[1].motor_id = 1;
    motor_pwm_mapping[1].pwm_channel_id = 1;
    motor_pwm_mapping[1].use_complementary = false;  
    motor_pwm_mapping[1].complementary_id = 0;
    
    // 获取已注册的PWM定时器ID
    et_PwmTimer_id timer15_id = PwmTimer8;  // TIM15对应的PwmTimer9
    
    // 创建PWM通道实例（TIM15通道1 - 电机0）
    et_PwmCh_id ch0 = drv_pwm_ch_create(&pwm_channels[0], timer15_id, 1);
    if (ch0 == PwmChSum) {
        MODULE_LOG_ERROR(&motor_log_obj, "Failed to create PWM channel 0 for Motor 0 (TIM15 CH1)");
        return false;
    }

    // 创建PWM通道实例（TIM15通道2 - 电机1）
    et_PwmCh_id ch1 = drv_pwm_ch_create(&pwm_channels[1], timer15_id, 2);
    if (ch1 == PwmChSum) {
        MODULE_LOG_ERROR(&motor_log_obj, "Failed to create PWM channel 1 for Motor 1 (TIM15 CH2)");
        return false;
    }    
    
    // 配置PWM通道0（电机0）
    pwm_channels[0].configure(&pwm_channels[0]);
    pwm_channels[0].set_duty_cycle(&pwm_channels[0], 10);  // 初始占空比设为10%
    pwm_channels[0].set_dead_time(&pwm_channels[0], dead_time);  // 使用全局变量中设置的死区时间
    
    // 配置PWM通道1（电机1）
    pwm_channels[1].configure(&pwm_channels[1]);
    pwm_channels[1].set_duty_cycle(&pwm_channels[1], 10);  // 初始占空比设为10%
    pwm_channels[1].set_dead_time(&pwm_channels[1], dead_time);  // 使用全局变量中设置的死区时间
    
    // 注册回调函数
#if PWM_ENABLE_UPDATE_INTERRUPT
    drv_pwm_ch_register_update_callback_impl(
    &pwm_channels[0], 
    motor_pwm_ch_update_callback, 
    &motor_id_args[0]);
    
    drv_pwm_ch_register_update_callback_impl(
    &pwm_channels[1], 
    motor_pwm_ch_update_callback, 
    &motor_id_args[1]);
#endif
    drv_pwm_ch_register_error_callback_impl(&pwm_channels[0], 
                                            motor_pwm_ch_error_callback, 
                                            &motor_id_args[0]);
    
    drv_pwm_ch_register_error_callback_impl(&pwm_channels[1], 
                                            motor_pwm_ch_error_callback, 
                                            &motor_id_args[1]);
    
    pwm_channel_count = 2; // 2个PWM通道
    motor_count = MOTOR_COUNT;
    
    MODULE_LOG_INFO(&motor_log_obj, "PWM channels initialized: %d channels, %d motors using TIM15", 
                    pwm_channel_count, motor_count);
    
    // 初始化电机状态
    for (int i = 0; i < MOTOR_COUNT; i++) {
        motor_status[i].motor_id = i;
        motor_status[i].running = false;
        motor_status[i].direction = MOTOR_DIRECTION_BACKWARD;  // 初始方向设为前进（值为1）
        motor_status[i].speed = 0;
        motor_status[i].duty_cycle = 10;  // 初始占空比设为10%
        motor_status[i].runtime_hours = 0;
        motor_status[i].total_revolutions = 0;
        
        // 初始化电机配置
        motor_config[i].motor_id = i;
        motor_config[i].max_speed = 3000;
        motor_config[i].min_speed = 0;
        motor_config[i].max_frequency = 10000;
        motor_config[i].min_frequency = 100;
        motor_config[i].acceleration_time = 1000;
        motor_config[i].deceleration_time = 1000;
#if MOTOR_ENABLE_SOFT_CONTROL
        motor_config[i].enable_soft_start = true;
#else
        motor_config[i].enable_soft_start = false;
#endif
#if MOTOR_ENABLE_BRAKE
        motor_config[i].enable_brake = true;
#else
        motor_config[i].enable_brake = false;
#endif
    }
    
    return true;
}

/**
 * @brief 处理电机命令
 * @param cmd 电机命令结构体
 */
static void motor_process_command(MotorCommand* cmd) {
    if (cmd->motor_id >= motor_count) {
        MODULE_LOG_ERROR(&motor_log_obj, "Invalid Motor ID: %d (max: %d)", 
                        cmd->motor_id, motor_count - 1);
        return;
    }
    
    // 获取对应电机的PWM通道
    st_pwm_channel_ptr pwm = motor_get_pwm_channel(cmd->motor_id);
    if (!pwm) {
        MODULE_LOG_ERROR(&motor_log_obj, "No PWM channel found for Motor %d", cmd->motor_id);
        return;
    }
    
    switch (cmd->cmd_type) {
        case MOTOR_CMD_SET_DUTY_CYCLE:
            pwm->set_duty_cycle(pwm, cmd->duty_cycle);
            MODULE_LOG_INFO(&motor_log_obj, "Set Motor %d Duty Cycle to %lu%%", cmd->motor_id, (unsigned long)cmd->duty_cycle);
            break;
            
        case MOTOR_CMD_SET_FREQUENCY: {
            et_PwmTimer_id timer_id = pwm->config.timer_id;
            if (timer_id != PwmTimerSum) {
                pwm_frequency = cmd->frequency;       
                if (pwm_frequency < 100) pwm_frequency = 100;
                if (pwm_frequency > 10000) pwm_frequency = 10000;
                
                MODULE_LOG_INFO(&motor_log_obj, "Set Motor %d Frequency to %luHz (Timer ID: %d)", 
                                cmd->motor_id, (unsigned long)pwm_frequency, timer_id);
                
                // TODO: 如果需要动态改变频率，需要调用定时器重新配置函数
                // drv_pwm_timer_set_frequency(timer_id, pwm_frequency);
            } else {
                MODULE_LOG_ERROR(&motor_log_obj, "Invalid Timer ID for Motor %d", cmd->motor_id);
            }
            break;
        }
            
        case MOTOR_CMD_SET_POLARITY:
            if (motor_is_complementary(cmd->motor_id)) {
                et_pwm_ch_polarity polarity = (et_pwm_ch_polarity)cmd->polarity;
                if (motor_pwm_mapping[cmd->motor_id].complementary_id == 1) {
                    polarity = (polarity == PWM_CH_POLARITY_HIGH) ? 
                                PWM_CH_POLARITY_LOW : PWM_CH_POLARITY_HIGH;
                }
                pwm->set_polarity(pwm, polarity);
            } else {
                pwm->set_polarity(pwm, (et_pwm_ch_polarity)cmd->polarity);
            }
            MODULE_LOG_INFO(&motor_log_obj, "Set Motor %d Polarity to %d", cmd->motor_id, cmd->polarity);
            break;
            
        case MOTOR_CMD_START:
            if (motor_status[cmd->motor_id].direction == MOTOR_DIRECTION_FORWARD) {
                st_pwm_channel_ptr pwm = motor_get_pwm_channel(cmd->motor_id);
                if (pwm) {
                    pwm->start(pwm);
                    motor_status[cmd->motor_id].running = true;  
                    MODULE_LOG_INFO(&motor_log_obj, "Start Motor %d FORWARD - TIM15 CH%d ON", cmd->motor_id, cmd->motor_id + 1);
                }
            } else if (motor_status[cmd->motor_id].direction == MOTOR_DIRECTION_BACKWARD) {
                st_pwm_channel_ptr pwm = motor_get_pwm_channel(cmd->motor_id);
                if (pwm) {
                    pwm->start(pwm);
                    motor_status[cmd->motor_id].running = true;  
                    MODULE_LOG_INFO(&motor_log_obj, "Start Motor %d BACKWARD - TIM15 CH%d ON", cmd->motor_id, cmd->motor_id + 1);
                }
            } else {
                st_pwm_channel_ptr pwm = motor_get_pwm_channel(cmd->motor_id);
                if (pwm) {
                    pwm->stop(pwm);
                }
                motor_status[cmd->motor_id].running = false;  
                MODULE_LOG_WARN(&motor_log_obj, "Start Motor %d FAILED - Invalid direction %d", cmd->motor_id, motor_status[cmd->motor_id].direction);
            }
            MODULE_LOG_INFO(&motor_log_obj, "Start Motor %d", cmd->motor_id);
            break;
            
        case MOTOR_CMD_STOP:{
            // 停止时两个PWM通道都停止
            st_pwm_channel_ptr pwm = motor_get_pwm_channel(cmd->motor_id);
            if (pwm) {
                pwm->stop(pwm);
            }
            motor_status[cmd->motor_id].running = false;
            motor_status[cmd->motor_id].speed = 0;
            motor_status[cmd->motor_id].direction = MOTOR_DIRECTION_STOP;
            
            // 停止时设置GPIO为制动状态
#if MOTOR_ENABLE_GPIO_PWM_CONTROL
            motor_set_gpio_direction(cmd->motor_id, MOTOR_GPIO_BRAKE);
#endif
            
            MODULE_LOG_INFO(&motor_log_obj, "Stop Motor %d", cmd->motor_id);
            break;
        }
            
        case MOTOR_CMD_SET_DEAD_TIME:
            pwm->set_dead_time(pwm, cmd->dead_time);
            MODULE_LOG_INFO(&motor_log_obj, "Set Motor %d Dead Time to %luµs", cmd->motor_id, (unsigned long)cmd->dead_time);
            break;
            
        case MOTOR_CMD_ENABLE_COMPLEMENTARY:
            if (motor_is_complementary(cmd->motor_id)) {
                pwm->enable_complementary(pwm, cmd->enable);
                MODULE_LOG_INFO(&motor_log_obj, "%s Motor %d Complementary Output", 
                               cmd->enable ? "Enable" : "Disable", cmd->motor_id);
            } else {
                MODULE_LOG_WARN(&motor_log_obj, "Motor %d does not support complementary output", 
                               cmd->motor_id);
            }
            break;
            
        case MOTOR_CMD_SET_SPEED:
            motor_set_speed(cmd->motor_id, cmd->speed);
            MODULE_LOG_INFO(&motor_log_obj, "Set Motor %d Speed to %ld", cmd->motor_id, (long)cmd->speed);
            break;
            
        case MOTOR_CMD_SET_DIRECTION:
            motor_set_direction(cmd->motor_id, cmd->direction);
            MODULE_LOG_INFO(&motor_log_obj, "Set Motor %d Direction to %d", cmd->motor_id, cmd->direction);
            break;
            
        default:
            MODULE_LOG_ERROR(&motor_log_obj, "Unknown Motor Command Type: %d", cmd->cmd_type);
            break;
    }
}

/**
 * @brief 电机控制任务函数
 * @param argument 任务参数
 */
void motor_task_func(void *argument) {
    MotorCommand cmd;
    
    MODULE_LOG_INFO(&motor_log_obj, "Motor Control Task Started");
        
    while (1) {
        // 等待电机命令
        if (xQueueReceive(motor_command_queue, &cmd, portMAX_DELAY) == pdTRUE) {
            motor_process_command(&cmd);
        }
        
#if MOTOR_ENABLE_SOFT_CONTROL
        // 处理软启动/软停止
        for (int i = 0; i < MOTOR_COUNT; i++) {
            if (soft_control[i].active) {
                uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
                uint32_t elapsed = current_time - soft_control[i].start_time;
                
                if (elapsed >= soft_control[i].duration) {
                    // 软控制完成
                    soft_control[i].active = false;
                    motor_status[i].speed = soft_control[i].target_speed;
                    MODULE_LOG_INFO(&motor_log_obj, "Motor %d Soft Control Completed, Target Speed: %ld", i, (long)soft_control[i].target_speed);
                } else {
                    // 计算当前速度
                    float progress = (float)elapsed / soft_control[i].duration;
                    int32_t current_speed = soft_control[i].start_speed + 
                                          (int32_t)((soft_control[i].target_speed - soft_control[i].start_speed) * progress);
                    
                    // 更新PWM占空比
                    uint32_t duty_cycle = abs(current_speed) * 100 / motor_config[i].max_speed;
                    if (duty_cycle > 100) duty_cycle = 100;
                    // 获取对应电机的PWM通道
                    st_pwm_channel_ptr pwm = motor_get_pwm_channel(i);
                    if (pwm && pwm->config.state != PWM_CH_STATE_UNINITIALIZED) {
                        pwm->set_duty_cycle(pwm, duty_cycle);
                    }
                }
            }
        }
#endif
        
        // 任务延时
        osDelay(10);
    }
}

#if MOTOR_ENABLE_MONITOR
/**
 * @brief 电机状态监控任务函数
 * @param argument 任务参数
 */
void motor_monitor_task_func(void *argument) {
    MODULE_LOG_INFO(&motor_log_obj, "Motor Monitor Task Started");
    
    while (1) {
        // 等待状态检查信号量
        if (xSemaphoreTake(motor_status_sem, portMAX_DELAY) == pdTRUE) {
            // 更新电机状态
            for (int i = 0; i < MOTOR_COUNT; i++) {
                // 获取对应电机的PWM通道
                st_pwm_channel_ptr pwm = motor_get_pwm_channel(i);
                if (pwm && pwm->config.state != PWM_CH_STATE_UNINITIALIZED) {
                    // 检查错误状态
                    if (motor_status[i].error_count > 0) {
                        MODULE_LOG_WARN(&motor_log_obj, "Motor %d Error Count: %lu", i, (unsigned long)motor_status[i].error_count);
                    }
                }
            }
            
            // 打印状态信息（每10次检查一次）
            static uint32_t status_counter = 0;
            status_counter++;
            if (status_counter % 10 == 0) {
                // 构建状态字符串
                char status_str[256] = "Motor Status: ";
                int offset = strlen(status_str);
                
                for (int i = 0; i < MOTOR_COUNT; i++) {
                    offset += snprintf(status_str + offset, sizeof(status_str) - offset,
                        "M%d[%s,%ldRPM,%s] ", i,
                        motor_status[i].running ? "ON" : "OFF", motor_status[i].speed,
                        motor_status[i].direction == MOTOR_DIRECTION_FORWARD ? "FWD" : 
                        motor_status[i].direction == MOTOR_DIRECTION_BACKWARD ? "BWD" : "STOP");
                }
                
                MODULE_LOG_DEBUG(&motor_log_obj, "%s", status_str);
            }
        }
    }
}
#else
/**
 * @brief 电机状态监控任务函数（禁用版本）
 * @param argument 任务参数
 */
void motor_monitor_task_func(void *argument) {
    MODULE_LOG_INFO(&motor_log_obj, "Motor Monitor Task Disabled");
    
    while (1) {
        // 监控功能已禁用，只进行基本延时
        osDelay(1000);
    }
}
#endif

/**
 * @brief 初始化电机任务
 */
void motor_task_init(void) {
    // 检查maintain模块是否已初始化
    if (!maintain_module_initialized()) {
        return;
    }
    
    // 初始化日志模块
    motor_log_obj.uart_dma_ptr = get_maintain_uart_instance();
    motor_log_obj.send = drv_uart_send_impl;
    motor_log_obj.register_tx_complete_callback = drv_uart_register_tx_complete_callback_impl;
    lib_uart_log_init(&motor_log_obj, "MOTOR", motor_log_level);
    
    // 注册日志等级参数的回调函数
    com_param_manager_set_write_callback(0x09, motor_log_level_write_callback, NULL);
    
    // 注册Motor模块调试参数的回调函数
    com_param_manager_set_write_callback(MOTOR_PARAM_MOTOR0_START_STOP, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_MOTOR1_START_STOP, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_MOTOR0_DIRECTION, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_MOTOR1_DIRECTION, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_MOTOR0_SPEED, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_MOTOR1_SPEED, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_PWM_FREQUENCY, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_PWM_DUTY_CYCLE, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_DEAD_TIME, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_SOFT_START_TIME, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_EMERGENCY_STOP, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_MOTOR0_DUTY_CYCLE, motor_param_write_callback, NULL);
    com_param_manager_set_write_callback(MOTOR_PARAM_MOTOR1_DUTY_CYCLE, motor_param_write_callback, NULL);
    
    // 注册Motor模块参数的读回调函数
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR0_START_STOP, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR1_START_STOP, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR0_DIRECTION, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR1_DIRECTION, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR0_SPEED, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR1_SPEED, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_PWM_FREQUENCY, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_PWM_DUTY_CYCLE, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_DEAD_TIME, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_SOFT_START_TIME, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR0_STATUS, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR1_STATUS, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR0_DUTY_CYCLE, motor_param_read_callback, NULL);
    com_param_manager_set_read_callback(MOTOR_PARAM_MOTOR1_DUTY_CYCLE, motor_param_read_callback, NULL);
    
    MODULE_LOG_INFO(&motor_log_obj, "Motor module initializing with new architecture...");
    
    // 创建命令队列
    motor_command_queue = xQueueCreate(10, sizeof(MotorCommand));
    if (motor_command_queue == NULL) {
        MODULE_LOG_ERROR(&motor_log_obj, "Motor Command Queue Creation Failed");
        return;
    }
    
    // 创建状态信号量
    motor_status_sem = xSemaphoreCreateBinary();
    if (motor_status_sem == NULL) {
        MODULE_LOG_ERROR(&motor_log_obj, "Motor Status Semaphore Creation Failed");
        return;
    }
    
    // 初始化PWM通道
    if (!motor_pwm_channels_init()) {
        MODULE_LOG_ERROR(&motor_log_obj, "PWM Channels Initialization Failed");
        return;
    }
    
    // 配置PWM管理器的函数指针
    pwm_mgr_instance.start_main_channel = (void (*)(void*))drv_pwm_ch_start_main_channel_impl;
    pwm_mgr_instance.stop_main_channel = (void (*)(void*))drv_pwm_ch_stop_main_channel_impl;
    pwm_mgr_instance.start_complementary_channel = (void (*)(void*))drv_pwm_ch_start_main_channel_impl;  // 对于TIM15，互补通道也使用主通道控制
    pwm_mgr_instance.stop_complementary_channel = (void (*)(void*))drv_pwm_ch_stop_main_channel_impl;   // 对于TIM15，互补通道也使用主通道控制    
    
    // 设置PWM通道指针
    pwm_mgr_instance.pwm_channel = &pwm_channels[0];
    
    // 配置PWM管理器
    lib_pwm_mgr_configure(&pwm_mgr_instance);

    // 设置电机初始方向并配置PWM通道
    for (int i = 0; i < MOTOR_COUNT; i++) {
        motor_set_direction(i, motor_status[i].direction);
    }
    
    // 初始化状态检查定时器
    motor_status_timer.SoftTime_id = SoftTime2;  // 使用SoftTime2
    drv_timer_countdown_create(&motor_status_timer);
    motor_status_timer.enable = drv_timer_countdown_enable;
    motor_status_timer.setr_argument(&motor_status_timer, PeriodicMode, 1000); // 1秒检查一次
    motor_status_timer.setr_call_back(&motor_status_timer, motor_status_check_callback, NULL);
    motor_status_timer.start(&motor_status_timer);
    
#if MOTOR_ENABLE_GPIO_PWM_CONTROL
    // 初始化电机0方向控制GPIO (PE4, PE7)
    drv_gpio_output_create(&motor0_direction_gpio[0], GPIOE, GPIO_PIN_4);   // PE4
    motor0_direction_gpio[0].initialize(&motor0_direction_gpio[0], NULL, 0, 0, NULL, NULL);
    motor0_direction_gpio[0].set_mode(&motor0_direction_gpio[0], GPIO_MODE_MANUAL);
    motor0_direction_gpio[0].set_low(&motor0_direction_gpio[0]);
    
    drv_gpio_output_create(&motor0_direction_gpio[1], GPIOE, GPIO_PIN_7);   // PE7
    motor0_direction_gpio[1].initialize(&motor0_direction_gpio[1], NULL, 0, 0, NULL, NULL);
    motor0_direction_gpio[1].set_mode(&motor0_direction_gpio[1], GPIO_MODE_MANUAL);
    motor0_direction_gpio[1].set_low(&motor0_direction_gpio[1]);
    
    // 初始化电机1方向控制GPIO (PE8, PE10)
    drv_gpio_output_create(&motor1_direction_gpio[0], GPIOE, GPIO_PIN_8);   // PE8
    motor1_direction_gpio[0].initialize(&motor1_direction_gpio[0], NULL, 0, 0, NULL, NULL);
    motor1_direction_gpio[0].set_mode(&motor1_direction_gpio[0], GPIO_MODE_MANUAL);
    motor1_direction_gpio[0].set_low(&motor1_direction_gpio[0]);
    
    drv_gpio_output_create(&motor1_direction_gpio[1], GPIOE, GPIO_PIN_10);  // PE10
    motor1_direction_gpio[1].initialize(&motor1_direction_gpio[1], NULL, 0, 0, NULL, NULL);
    motor1_direction_gpio[1].set_mode(&motor1_direction_gpio[1], GPIO_MODE_MANUAL);
    motor1_direction_gpio[1].set_low(&motor1_direction_gpio[1]);
    
    MODULE_LOG_INFO(&motor_log_obj, "Motor direction GPIO initialized: Motor0(PE4,PE7), Motor1(PE8,PE10)");
#endif  
    
    // 创建电机控制任务
    motor_taskHandle = osThreadNew(motor_task_func, NULL, &motor_task_attributes);
    if (motor_taskHandle == NULL) {
        MODULE_LOG_ERROR(&motor_log_obj, "Motor Control Task Creation Failed");
        return;
    }
    
    // 创建电机监控任务
    motor_monitor_taskHandle = osThreadNew(motor_monitor_task_func, NULL, &motor_monitor_task_attributes);
    if (motor_monitor_taskHandle == NULL) {
        MODULE_LOG_ERROR(&motor_log_obj, "Motor Monitor Task Creation Failed");
        return;
    }
    
    MODULE_LOG_INFO(&motor_log_obj, "Motor Task Initialization Completed with New Architecture");
}

/**
 * @brief 发送电机控制命令到命令队列
 * @param cmd 电机控制命令指针
 * @return 是否成功发送到队列
 */
bool motor_send_command(MotorCommand* cmd) {
    if (cmd == NULL || motor_command_queue == NULL) {
        return false;
    }
    
    return (xQueueSend(motor_command_queue, cmd, pdMS_TO_TICKS(100)) == pdTRUE);
}

/**
 * @brief 获取指定电机的状态信息
 * @param motor_id 电机ID (0或1)
 * @return 电机状态指针，失败返回NULL
 */
MotorStatus* motor_get_status(uint8_t motor_id) {
    if (motor_id >= 2) {
        return NULL;
    }
    return &motor_status[motor_id];
}

/**
 * @brief 获取指定电机的配置信息
 * @param motor_id 电机ID (0或1)
 * @return 电机配置指针，失败返回NULL
 */
MotorConfig* motor_get_config(uint8_t motor_id) {
    if (motor_id >= 2) {
        return NULL;
    }
    return &motor_config[motor_id];
}

/**
 * @brief 设置指定电机的配置信息
 * @param motor_id 电机ID (0或1)
 * @param config 电机配置指针
 * @return 是否设置成功
 */
bool motor_set_config(uint8_t motor_id, MotorConfig* config) {
    if (motor_id >= 2 || config == NULL) {
        return false;
    }
    
    motor_config[motor_id] = *config;
    motor_config[motor_id].motor_id = motor_id;
    return true;
}

/**
 * @brief 紧急停止所有电机
 * @details 立即停止所有电机，包括软控制功能，并设置GPIO为制动状态
 */
void motor_emergency_stop(void) {
    MotorCommand cmd;
    cmd.cmd_type = MOTOR_CMD_STOP;
    
    for (int i = 0; i < 2; i++) {
        cmd.motor_id = i;
        motor_send_command(&cmd);
#if MOTOR_ENABLE_SOFT_CONTROL
        soft_control[i].active = false; // 停止软控制
#endif
        
        // 紧急停止时设置GPIO为制动状态
#if MOTOR_ENABLE_GPIO_PWM_CONTROL
        motor_set_gpio_direction(i, MOTOR_GPIO_BRAKE);
#endif
    }
    
    MODULE_LOG_WARN(&motor_log_obj, "Emergency Stop All Motors");
}

#if MOTOR_ENABLE_SOFT_CONTROL
/**
 * @brief 电机软启动功能
 * @param motor_id 电机ID (0或1)
 * @param target_speed 目标速度 (RPM)
 * @param duration_ms 软启动持续时间 (毫秒)
 * @details 在指定时间内平滑地从当前速度过渡到目标速度
 */
void motor_soft_start(uint8_t motor_id, uint32_t target_speed, uint32_t duration_ms) {
    if (motor_id >= 2) return;
    
    soft_control[motor_id].active = true;
    soft_control[motor_id].start_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
    soft_control[motor_id].duration = duration_ms;
    soft_control[motor_id].start_speed = motor_status[motor_id].speed;
    soft_control[motor_id].target_speed = target_speed;
    soft_control[motor_id].motor_id = motor_id;
    
#if MOTOR_ENABLE_GPIO_PWM_CONTROL
    // 软启动时，如果目标速度非0，GPIO输出高电平
    if (target_speed != 0) {
        motor_gpio_output_obj.set_high(&motor_gpio_output_obj);
    }
#endif
    
    MODULE_LOG_INFO(&motor_log_obj, "Motor %d Soft Start: from %ld to %lu, duration %lums", 
           motor_id, soft_control[motor_id].start_speed, target_speed, duration_ms);
}

/**
 * @brief 电机软停止功能
 * @param motor_id 电机ID (0或1)
 * @param duration_ms 软停止持续时间 (毫秒)
 * @details 在指定时间内平滑地从当前速度过渡到停止
 */
void motor_soft_stop(uint8_t motor_id, uint32_t duration_ms) {
#if MOTOR_ENABLE_GPIO_PWM_CONTROL
    // 软停止时，GPIO输出低电平
    motor_gpio_output_obj.set_low(&motor_gpio_output_obj);
#endif
    motor_soft_start(motor_id, 0, duration_ms);
}
#else
/**
 * @brief 电机软启动功能（已禁用版本）
 * @param motor_id 电机ID (0或1)
 * @param target_speed 目标速度 (RPM)
 * @param duration_ms 软启动持续时间 (毫秒，已忽略)
 * @details 软启动功能已禁用，直接设置目标速度
 */
void motor_soft_start(uint8_t motor_id, uint32_t target_speed, uint32_t duration_ms) {
    // 软启动功能已禁用，直接设置目标速度
    if (motor_id >= motor_count) return;
    
    motor_set_speed(motor_id, target_speed);
    MODULE_LOG_INFO(&motor_log_obj, "Motor %d Soft Start disabled, direct set speed to %lu", 
           motor_id, target_speed);
}

/**
 * @brief 电机软停止功能（已禁用版本）
 * @param motor_id 电机ID (0或1)
 * @param duration_ms 软停止持续时间 (毫秒，已忽略)
 * @details 软停止功能已禁用，直接停止电机
 */
void motor_soft_stop(uint8_t motor_id, uint32_t duration_ms) {
    // 软停止功能已禁用，直接停止
    if (motor_id >= motor_count) return;
    
    motor_set_speed(motor_id, 0);
    MODULE_LOG_INFO(&motor_log_obj, "Motor %d Soft Stop disabled, direct stop", motor_id);
}
#endif

/**
 * @brief 设置电机速度
 * @param motor_id 电机ID (0或1)
 * @param speed 目标速度 (RPM，负值表示反转)
 * @return 是否设置成功
 * @details 自动限制在最大速度范围内，并设置相应的PWM占空比
 */
bool motor_set_speed(uint8_t motor_id, int32_t speed) {
    if (motor_id >= motor_count) return false;
    
    MotorConfig* config = &motor_config[motor_id];
    if (abs(speed) > config->max_speed) {
        speed = (speed > 0) ? config->max_speed : -config->max_speed;
    }
    
    motor_status[motor_id].speed = speed;
    motor_status[motor_id].running = (speed != 0);
    
    // 计算占空比
    uint32_t duty_cycle = abs(speed) * 100 / config->max_speed;
    if (duty_cycle > 100) duty_cycle = 100;
    
    // 设置PWM占空比（获取对应电机的PWM通道）
    st_pwm_channel_ptr pwm = motor_get_pwm_channel(motor_id);
    if (pwm && pwm->config.state != PWM_CH_STATE_UNINITIALIZED) {
        pwm->set_duty_cycle(pwm, duty_cycle);
    }
    
    return true;
}

/**
 * @brief 设置电机方向
 * @param motor_id 电机ID (0或1)
 * @param direction 电机方向 (1:正转, 2:反转, 0:停止)
 * @return 是否设置成功
 * @details 如果电机正在运行，会自动调整PWM通道配置，同时控制GPIO方向引脚
 */
bool motor_set_direction(uint8_t motor_id, uint8_t direction) {
    if (motor_id >= motor_count) return false;
    
    motor_status[motor_id].direction = direction;
    
    // 根据方向设置GPIO引脚状态
#if MOTOR_ENABLE_GPIO_PWM_CONTROL
    uint8_t gpio_direction;
    switch (direction) {
        case MOTOR_DIRECTION_FORWARD:   // 正转
            gpio_direction = MOTOR_GPIO_FORWARD;
            break;
        case MOTOR_DIRECTION_BACKWARD:  // 反转
            gpio_direction = MOTOR_GPIO_BACKWARD;
            break;
        case MOTOR_DIRECTION_STOP:      // 停止
        default:
            gpio_direction = MOTOR_GPIO_BRAKE;
            break;
    }
    motor_set_gpio_direction(motor_id, gpio_direction);
#endif
    
    // 如果电机正在运行，需要根据新方向调整PWM通道
    if (motor_status[motor_id].running) {
        st_pwm_channel_ptr pwm = motor_get_pwm_channel(motor_id);
        if (pwm && pwm->config.state != PWM_CH_STATE_UNINITIALIZED) {
            MODULE_LOG_INFO(&motor_log_obj, "Motor %d direction changed to %d", motor_id, direction);
        }
    }
    
    return true;
}

/**
 * @brief 启动指定电机
 * @param motor_id 电机ID (0或1)
 * @return 是否启动成功
 * @details 如果占空比为0，会自动设置默认10%占空比
 */
bool motor_start(uint8_t motor_id) {
    if (motor_id >= motor_count) return false;
    
    // 先设置占空比，再启动PWM
    st_pwm_channel_ptr pwm = motor_get_pwm_channel(motor_id);
    if (pwm && pwm->config.state != PWM_CH_STATE_UNINITIALIZED) {
        // 如果占空比为0，设置一个默认值（10%）
        if (pwm->config.duty_cycle == 0) {
            pwm->set_duty_cycle(pwm, 10);  // 设置默认10%占空比
            MODULE_LOG_INFO(&motor_log_obj, "Motor %d: Set default duty cycle to 10%%", motor_id);
        }
    }
    
    MotorCommand cmd;
    cmd.cmd_type = MOTOR_CMD_START;
    cmd.motor_id = motor_id;
    return motor_send_command(&cmd);
}

/**
 * @brief 停止指定电机
 * @param motor_id 电机ID (0或1)
 * @return 是否停止成功
 */
bool motor_stop(uint8_t motor_id) {
    if (motor_id >= motor_count) return false;
    
    MotorCommand cmd;
    cmd.cmd_type = MOTOR_CMD_STOP;
    cmd.motor_id = motor_id;
    return motor_send_command(&cmd);
}

#if MOTOR_ENABLE_BRAKE
/**
 * @brief 电机制动功能
 * @param motor_id 电机ID (0或1)
 * @return 是否制动成功
 * @details 使用软停止功能在100ms内快速停止电机
 */
bool motor_brake(uint8_t motor_id) {
    if (motor_id >= motor_count) return false;
    
    // 快速停止
    motor_soft_stop(motor_id, 100);
    return true;
}
#else
/**
 * @brief 电机制动功能（已禁用版本）
 * @param motor_id 电机ID (0或1)
 * @return 是否制动成功
 * @details 制动功能已禁用，直接停止电机
 */
bool motor_brake(uint8_t motor_id) {
    if (motor_id >= motor_count) return false;
    
    // 制动功能已禁用，直接停止
    motor_set_speed(motor_id, 0);
    MODULE_LOG_INFO(&motor_log_obj, "Motor %d Brake disabled, direct stop", motor_id);
    return true;
}
#endif

// 电机状态查询函数实现
/**
 * @brief 检查指定电机是否正在运行
 * @param motor_id 电机ID (0或1)
 * @return 是否正在运行
 */
bool motor_is_running(uint8_t motor_id) {
    if (motor_id >= motor_count) return false;
    return motor_status[motor_id].running;
}

/**
 * @brief 获取指定电机的当前速度
 * @param motor_id 电机ID (0或1)
 * @return 当前速度 (RPM)
 */
int32_t motor_get_current_speed(uint8_t motor_id) {
    if (motor_id >= motor_count) return 0;
    return motor_status[motor_id].speed;
}

/**
 * @brief 获取指定电机的当前方向
 * @param motor_id 电机ID (0或1)
 * @return 当前方向 (1:正转, 2:反转, 0:停止)
 */
uint8_t motor_get_current_direction(uint8_t motor_id) {
    if (motor_id >= motor_count) return MOTOR_DIRECTION_STOP;
    return motor_status[motor_id].direction;
}

/**
 * @brief 获取指定电机的运行时间
 * @param motor_id 电机ID (0或1)
 * @return 运行时间 (小时)
 */
uint32_t motor_get_runtime_hours(uint8_t motor_id) {
    if (motor_id >= motor_count) return 0;
    return motor_status[motor_id].runtime_hours;
}

/**
 * @brief 获取指定电机的总转数
 * @param motor_id 电机ID (0或1)
 * @return 总转数
 */
uint32_t motor_get_total_revolutions(uint8_t motor_id) {
    if (motor_id >= motor_count) return 0;
    return motor_status[motor_id].total_revolutions;
}

// 电机错误处理函数实现
/**
 * @brief 获取指定电机的错误计数
 * @param motor_id 电机ID (0或1)
 * @return 错误计数
 */
uint32_t motor_get_error_count(uint8_t motor_id) {
    if (motor_id >= motor_count) return 0;
    return motor_status[motor_id].error_count;
}

/**
 * @brief 清除指定电机的错误计数
 * @param motor_id 电机ID (0或1)
 */
void motor_clear_error(uint8_t motor_id) {
    if (motor_id >= motor_count) return;
    motor_status[motor_id].error_count = 0;
}

/**
 * @brief 获取错误代码对应的错误描述字符串
 * @param error_code 错误代码
 * @return 错误描述字符串
 */
const char* motor_get_error_string(uint32_t error_code) {
    if (error_code < sizeof(error_strings) / sizeof(error_strings[0])) {
        return error_strings[error_code];
    }
    return "Unknown Error";
}

/**
 * @brief 通过GPIO设置电机方向
 * @param motor_id 电机ID (0或1)
 * @param direction 方向控制值
 * @details 
 * 电机0 (PE4, PE7):
 *   PE4=0,PE7=0: 制动
 *   PE4=0,PE7=1: 正转
 *   PE4=1,PE7=0: 反转
 *   PE4=1,PE7=1: 制动2
 * 
 * 电机1 (PE8, PE10):
 *   PE8=0,PE10=0: 制动
 *   PE8=0,PE10=1: 正转
 *   PE8=1,PE10=0: 反转
 *   PE8=1,PE10=1: 制动2
 */
static void motor_set_gpio_direction(uint8_t motor_id, uint8_t direction) {
#if MOTOR_ENABLE_GPIO_PWM_CONTROL
    if (motor_id >= MOTOR_COUNT) return;
    
    st_gpio_output* gpio_array = (motor_id == 0) ? motor0_direction_gpio : motor1_direction_gpio;
    const char* motor_name = (motor_id == 0) ? "Motor0" : "Motor1";
    
    switch (direction) {
        case MOTOR_GPIO_BRAKE:  // 制动 (0,0)
            gpio_array[0].set_low(&gpio_array[0]);
            gpio_array[1].set_low(&gpio_array[1]);
            MODULE_LOG_INFO(&motor_log_obj, "%s GPIO Direction: BRAKE (0,0)", motor_name);
            break;
            
        case MOTOR_GPIO_FORWARD:  // 正转 (0,1)
            gpio_array[0].set_low(&gpio_array[0]);
            gpio_array[1].set_high(&gpio_array[1]);
            MODULE_LOG_INFO(&motor_log_obj, "%s GPIO Direction: FORWARD (0,1)", motor_name);
            break;
            
        case MOTOR_GPIO_BACKWARD:  // 反转 (1,0)
            gpio_array[0].set_high(&gpio_array[0]);
            gpio_array[1].set_low(&gpio_array[1]);
            MODULE_LOG_INFO(&motor_log_obj, "%s GPIO Direction: BACKWARD (1,0)", motor_name);
            break;
            
        case MOTOR_GPIO_BRAKE2:  // 制动2 (1,1)
            gpio_array[0].set_high(&gpio_array[0]);
            gpio_array[1].set_high(&gpio_array[1]);
            MODULE_LOG_INFO(&motor_log_obj, "%s GPIO Direction: BRAKE2 (1,1)", motor_name);
            break;
            
        default:
            MODULE_LOG_WARN(&motor_log_obj, "%s Invalid GPIO Direction: %d", motor_name, direction);
            break;
    }
#endif
}
/*---End of File----------------------------------------------------*/ 
