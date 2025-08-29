/**
  ******************************************************************************
  * @file:    bldc.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * BLDC电机控制任务实现
  ******************************************************************************
  */

#include "bldc.h"
#include "drv_pwm_hr_ch.h"
#include "lib_pwm_hr_mgr.h"
#include "lib_uart_log.h"
#include "com.h"

// BLDC任务句柄
static osThreadId_t bldc_taskHandle;
const osThreadAttr_t bldc_task_attributes = {
    .name = "bldc_task",
    .stack_size = 1024 * 4,
    .priority = (osPriority_t) osPriorityNormal,
};

// BLDC日志对象
static st_uart_log bldc_log_obj;
uint8_t bldc_log_level = LOG_LEVEL_INFO;

// BLDC电机实例数组
static st_pwm_hr_channel bldc_instances[BLDC_COUNT];
static st_pwm_hr_manager bldc_mgr_instances[BLDC_COUNT];

// BLDC电机状态数组
static BldcStatus bldc_status[BLDC_COUNT];
static BldcConfig bldc_config[BLDC_COUNT];

// BLDC命令队列
static QueueHandle_t bldc_command_queue;
static SemaphoreHandle_t bldc_status_sem;

// BLDC参数列表（现在由com模块统一管理）

// 私有函数声明
static void bldc_param_read_callback(uint8_t param_id, void* value, uint8_t* length, void* user_data);
static void bldc_param_write_callback(uint8_t param_id, const void* value, uint8_t length, void* user_data);

static bool bldc_instances_init(void);
static void bldc_task_func(void* argument);

/**
 * @brief BLDC参数读取回调函数
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数长度指针
 * @param user_data 用户数据
 */
static void bldc_param_read_callback(uint8_t param_id, void* value, uint8_t* length, void* user_data) {
    if (value == NULL || length == NULL) return;
    
    uint8_t motor_id = param_id / 6; // 每个电机6个参数
    uint8_t param_type = param_id % 6; // 参数类型
    
    if (motor_id >= BLDC_COUNT) return;
    
    switch (param_type) {
        case 0: // SPEED
            *((uint32_t*)value) = bldc_status[motor_id].speed;
            *length = sizeof(uint32_t);
            break;
        case 1: // FREQUENCY
            *((uint32_t*)value) = bldc_status[motor_id].frequency;
            *length = sizeof(uint32_t);
            break;
        case 2: // DUTY_CYCLE
            *((uint32_t*)value) = bldc_status[motor_id].duty_cycle;
            *length = sizeof(uint32_t);
            break;
        case 3: // DEAD_TIME
            *((uint32_t*)value) = bldc_status[motor_id].dead_time_ns;
            *length = sizeof(uint32_t);
            break;
        case 4: // DIRECTION
            *((uint8_t*)value) = bldc_status[motor_id].direction;
            *length = sizeof(uint8_t);
            break;
        case 5: // STATUS
            *((uint8_t*)value) = bldc_status[motor_id].state;
            *length = sizeof(uint8_t);
            break;
    }
}

/**
 * @brief BLDC参数写入回调函数
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数长度
 * @param user_data 用户数据
 */
static void bldc_param_write_callback(uint8_t param_id, const void* value, uint8_t length, void* user_data) {
    if (value == NULL) return;
    
    uint8_t motor_id = param_id / 6; // 每个电机6个参数
    uint8_t param_type = param_id % 6; // 参数类型
    
    if (motor_id >= BLDC_COUNT) return;
    
    switch (param_type) {
        case 0: // SPEED
            if (length == sizeof(uint32_t)) {
                bldc_set_speed(motor_id, *((uint32_t*)value));
            }
            break;
        case 1: // FREQUENCY
            if (length == sizeof(uint32_t)) {
                bldc_set_frequency(motor_id, *((uint32_t*)value));
            }
            break;
        case 2: // DUTY_CYCLE
            if (length == sizeof(uint32_t)) {
                bldc_set_duty_cycle(motor_id, *((uint32_t*)value));
            }
            break;
        case 3: // DEAD_TIME
            if (length == sizeof(uint32_t)) {
                bldc_set_dead_time(motor_id, *((uint32_t*)value));
            }
            break;
        case 4: // DIRECTION
            if (length == sizeof(uint8_t)) {
                bldc_set_direction(motor_id, *((uint8_t*)value));
            }
            break;
    }
}



/**
 * @brief 初始化BLDC实例
 * @return bool 初始化是否成功
 */
static bool bldc_instances_init(void) {
    // 创建6个BLDC电机实例，对应HRTIM的6个定时器
    for (int i = 0; i < BLDC_COUNT; i++) {
        if (drv_pwm_hr_ch_create(&bldc_instances[i], i) != 0) {
            MODULE_LOG_ERROR(&bldc_log_obj, "Failed to create BLDC motor %d", i);
            return false;
        }
        
        // 配置BLDC管理器
        st_pwm_hr_manager_config config = {
            .id = i,
            .pwm_hr_ptr = &bldc_instances[i],
            .set_frequency = (PwmHrSetFrequencyFunc)bldc_instances[i].set_frequency,
            .set_duty_cycle = (PwmHrSetDutyCycleFunc)bldc_instances[i].set_duty_cycle,
            .set_dead_time = (PwmHrSetDeadTimeFunc)bldc_instances[i].set_dead_time,
            .start = (PwmHrStartFunc)bldc_instances[i].start,
            .stop = (PwmHrStopFunc)bldc_instances[i].stop,
            .enable_complementary = (PwmHrEnableComplementaryFunc)bldc_instances[i].enable_complementary
        };
        
        lib_pwm_hr_mgr_configure(&bldc_mgr_instances[i], &config);
    }
    
    MODULE_LOG_INFO(&bldc_log_obj, "BLDC instances initialized: %d motors", BLDC_COUNT);
    return true;
}

/**
 * @brief BLDC任务函数
 * @param argument 任务参数
 */
static void bldc_task_func(void* argument) {
    BldcCommand cmd;
    
    while (1) {
        // 从命令队列接收命令
        if (xQueueReceive(bldc_command_queue, &cmd, portMAX_DELAY) == pdTRUE) {
            // 处理BLDC命令
            switch (cmd.cmd_type) {
                case BLDC_CMD_START:
                    if (cmd.motor_id < BLDC_COUNT) {
                        bldc_start_motor(cmd.motor_id);
                    }
                    break;
                case BLDC_CMD_STOP:
                    if (cmd.motor_id < BLDC_COUNT) {
                        bldc_stop_motor(cmd.motor_id);
                    }
                    break;
                case BLDC_CMD_SET_SPEED:
                    if (cmd.motor_id < BLDC_COUNT) {
                        bldc_set_speed(cmd.motor_id, cmd.speed);
                    }
                    break;
                case BLDC_CMD_SET_FREQUENCY:
                    if (cmd.motor_id < BLDC_COUNT) {
                        bldc_set_frequency(cmd.motor_id, cmd.frequency);
                    }
                    break;
                case BLDC_CMD_SET_DUTY_CYCLE:
                    if (cmd.motor_id < BLDC_COUNT) {
                        bldc_set_duty_cycle(cmd.motor_id, cmd.duty_cycle);
                    }
                    break;
                case BLDC_CMD_SET_DEAD_TIME:
                    if (cmd.motor_id < BLDC_COUNT) {
                        bldc_set_dead_time(cmd.motor_id, cmd.dead_time_ns);
                    }
                    break;
                case BLDC_CMD_SET_DIRECTION:
                    if (cmd.motor_id < BLDC_COUNT) {
                        bldc_set_direction(cmd.motor_id, cmd.direction);
                    }
                    break;
                case BLDC_CMD_GET_STATUS:
                    if (cmd.motor_id < BLDC_COUNT) {
                        bldc_update_status(cmd.motor_id);
                    }
                    break;
                default:
                    MODULE_LOG_WARN(&bldc_log_obj, "Unknown BLDC command: %d", cmd.cmd_type);
                    break;
            }
        }
    }
}

/**
 * @brief BLDC任务初始化
 */
void bldc_task_init(void) {
    MODULE_LOG_INFO(&bldc_log_obj, "Initializing BLDC module...");
    
    // 初始化日志对象
    lib_uart_log_init(&bldc_log_obj, "BLDC", LOG_LEVEL_INFO);
    
    // 初始化BLDC状态数组
    for (int i = 0; i < BLDC_COUNT; i++) {
        bldc_status[i].motor_id = i;
        bldc_status[i].state = BLDC_STATE_STOPPED;
        bldc_status[i].direction = BLDC_DIRECTION_FORWARD;
        bldc_status[i].speed = 0;
        bldc_status[i].frequency = 10000;      // 默认10kHz
        bldc_status[i].duty_cycle = 50;        // 默认50%占空比
        bldc_status[i].dead_time_ns = 500;     // 默认500ns死区时间
        bldc_status[i].complementary_enabled = true;
    }
    
    // 初始化BLDC配置数组
    for (int i = 0; i < BLDC_COUNT; i++) {
        bldc_config[i].motor_id = i;
        bldc_config[i].max_speed = 10000;      // 最大转速10000 RPM
        bldc_config[i].min_speed = 0;          // 最小转速0 RPM
        bldc_config[i].max_frequency = 100000; // 最大频率100kHz
        bldc_config[i].min_frequency = 1000;   // 最小频率1kHz
        bldc_config[i].max_dead_time_ns = 10000; // 最大死区时间10us
        bldc_config[i].min_dead_time_ns = 100;   // 最小死区时间100ns
    }
    
    // 初始化BLDC实例
    if (!bldc_instances_init()) {
        MODULE_LOG_ERROR(&bldc_log_obj, "BLDC instances initialization failed");
        return;
    }
    
    // 创建命令队列
    bldc_command_queue = xQueueCreate(10, sizeof(BldcCommand));
    if (bldc_command_queue == NULL) {
        MODULE_LOG_ERROR(&bldc_log_obj, "BLDC Command Queue Creation Failed");
        return;
    }
    
    // 创建状态信号量
    bldc_status_sem = xSemaphoreCreateBinary();
    if (bldc_status_sem == NULL) {
        MODULE_LOG_ERROR(&bldc_log_obj, "BLDC Status Semaphore Creation Failed");
        return;
    }
    
    // 创建BLDC任务
    bldc_taskHandle = osThreadNew(bldc_task_func, NULL, &bldc_task_attributes);
    if (bldc_taskHandle == NULL) {
        MODULE_LOG_ERROR(&bldc_log_obj, "BLDC Task Creation Failed");
        return;
    }
    
    MODULE_LOG_INFO(&bldc_log_obj, "BLDC Task Initialization Completed");
}

/**
 * @brief BLDC任务反初始化
 */
void bldc_task_deinit(void) {
    // 停止所有BLDC电机
    for (int i = 0; i < BLDC_COUNT; i++) {
        bldc_stop_motor(i);
    }
    
    // 删除任务
    if (bldc_taskHandle != NULL) {
        osThreadTerminate(bldc_taskHandle);
        bldc_taskHandle = NULL;
    }
    
    // 删除队列和信号量
    if (bldc_command_queue != NULL) {
        vQueueDelete(bldc_command_queue);
        bldc_command_queue = NULL;
    }
    
    if (bldc_status_sem != NULL) {
        vSemaphoreDelete(bldc_status_sem);
        bldc_status_sem = NULL;
    }
    
    MODULE_LOG_INFO(&bldc_log_obj, "BLDC module deinitialized");
}

/**
 * @brief 启动指定BLDC电机
 * @param motor_id 电机ID
 * @return bool 是否成功
 */
bool bldc_start_motor(uint8_t motor_id) {
    if (motor_id >= BLDC_COUNT) {
        return false;
    }
    
    if (lib_pwm_hr_mgr_start_pwm(&bldc_mgr_instances[motor_id])) {
        bldc_status[motor_id].state = BLDC_STATE_RUNNING;
        MODULE_LOG_INFO(&bldc_log_obj, "BLDC motor %d started", motor_id);
        return true;
    }
    
    MODULE_LOG_ERROR(&bldc_log_obj, "Failed to start BLDC motor %d", motor_id);
    return false;
}

/**
 * @brief 停止指定BLDC电机
 * @param motor_id 电机ID
 * @return bool 是否成功
 */
bool bldc_stop_motor(uint8_t motor_id) {
    if (motor_id >= BLDC_COUNT) {
        return false;
    }
    
    if (lib_pwm_hr_mgr_stop_pwm(&bldc_mgr_instances[motor_id])) {
        bldc_status[motor_id].state = BLDC_STATE_STOPPED;
        bldc_status[motor_id].speed = 0;
        MODULE_LOG_INFO(&bldc_log_obj, "BLDC motor %d stopped", motor_id);
        return true;
    }
    
    MODULE_LOG_ERROR(&bldc_log_obj, "Failed to stop BLDC motor %d", motor_id);
    return false;
}

/**
 * @brief 设置指定BLDC电机的转速
 * @param motor_id 电机ID
 * @param speed 目标转速 (RPM)
 * @return bool 是否成功
 */
bool bldc_set_speed(uint8_t motor_id, uint32_t speed) {
    if (motor_id >= BLDC_COUNT) {
        return false;
    }
    
    // 限制转速范围
    if (speed > bldc_config[motor_id].max_speed) {
        speed = bldc_config[motor_id].max_speed;
    }
    
    bldc_status[motor_id].speed = speed;
    
    // 根据转速调整占空比（简单的线性映射）
    uint32_t duty_cycle = (speed * 100) / bldc_config[motor_id].max_speed;
    if (duty_cycle > 100) duty_cycle = 100;
    
    lib_pwm_hr_mgr_set_duty_cycle(&bldc_mgr_instances[motor_id], duty_cycle);
    bldc_status[motor_id].duty_cycle = duty_cycle;
    
    MODULE_LOG_INFO(&bldc_log_obj, "BLDC motor %d speed set to %lu RPM (duty: %lu%%)", 
                    motor_id, speed, duty_cycle);
    
    return true;
}

/**
 * @brief 设置指定BLDC电机的PWM频率
 * @param motor_id 电机ID
 * @param frequency 目标频率 (Hz)
 * @return bool 是否成功
 */
bool bldc_set_frequency(uint8_t motor_id, uint32_t frequency) {
    if (motor_id >= BLDC_COUNT) {
        return false;
    }
    
    // 限制频率范围
    if (frequency < bldc_config[motor_id].min_frequency) {
        frequency = bldc_config[motor_id].min_frequency;
    } else if (frequency > bldc_config[motor_id].max_frequency) {
        frequency = bldc_config[motor_id].max_frequency;
    }
    
    if (lib_pwm_hr_mgr_set_frequency(&bldc_mgr_instances[motor_id], frequency)) {
        bldc_status[motor_id].frequency = frequency;
        MODULE_LOG_INFO(&bldc_log_obj, "BLDC motor %d frequency set to %lu Hz", motor_id, frequency);
        return true;
    }
    
    MODULE_LOG_ERROR(&bldc_log_obj, "Failed to set BLDC motor %d frequency to %lu Hz", motor_id, frequency);
    return false;
}

/**
 * @brief 设置指定BLDC电机的占空比
 * @param motor_id 电机ID
 * @param duty_cycle 目标占空比 (0-100)
 * @return bool 是否成功
 */
bool bldc_set_duty_cycle(uint8_t motor_id, uint32_t duty_cycle) {
    if (motor_id >= BLDC_COUNT) {
        return false;
    }
    
    if (duty_cycle > 100) {
        duty_cycle = 100;
    }
    
    if (lib_pwm_hr_mgr_set_duty_cycle(&bldc_mgr_instances[motor_id], duty_cycle)) {
        bldc_status[motor_id].duty_cycle = duty_cycle;
        MODULE_LOG_INFO(&bldc_log_obj, "BLDC motor %d duty cycle set to %lu%%", motor_id, duty_cycle);
        return true;
    }
    
    MODULE_LOG_ERROR(&bldc_log_obj, "Failed to set BLDC motor %d duty cycle to %lu%%", motor_id, duty_cycle);
    return false;
}

/**
 * @brief 设置指定BLDC电机的死区时间
 * @param motor_id 电机ID
 * @param dead_time_ns 目标死区时间 (纳秒)
 * @return bool 是否成功
 */
bool bldc_set_dead_time(uint8_t motor_id, uint32_t dead_time_ns) {
    if (motor_id >= BLDC_COUNT) {
        return false;
    }
    
    // 限制死区时间范围
    if (dead_time_ns < bldc_config[motor_id].min_dead_time_ns) {
        dead_time_ns = bldc_config[motor_id].min_dead_time_ns;
    } else if (dead_time_ns > bldc_config[motor_id].max_dead_time_ns) {
        dead_time_ns = bldc_config[motor_id].max_dead_time_ns;
    }
    
    if (lib_pwm_hr_mgr_set_dead_time(&bldc_mgr_instances[motor_id], dead_time_ns)) {
        bldc_status[motor_id].dead_time_ns = dead_time_ns;
        MODULE_LOG_INFO(&bldc_log_obj, "BLDC motor %d dead time set to %lu ns", motor_id, dead_time_ns);
        return true;
    }
    
    MODULE_LOG_ERROR(&bldc_log_obj, "Failed to set BLDC motor %d dead time to %lu ns", motor_id, dead_time_ns);
    return false;
}

/**
 * @brief 设置指定BLDC电机的方向
 * @param motor_id 电机ID
 * @param direction 目标方向
 * @return bool 是否成功
 */
bool bldc_set_direction(uint8_t motor_id, BldcDirection direction) {
    if (motor_id >= BLDC_COUNT) {
        return false;
    }
    
    bldc_status[motor_id].direction = direction;
    
    // 这里可以添加方向控制逻辑，比如交换PWM通道等
    MODULE_LOG_INFO(&bldc_log_obj, "BLDC motor %d direction set to %s", 
                    motor_id, (direction == BLDC_DIRECTION_FORWARD) ? "FORWARD" : "REVERSE");
    
    return true;
}

/**
 * @brief 获取指定BLDC电机的状态
 * @param motor_id 电机ID
 * @return BLDC状态指针
 */
BldcStatus* bldc_get_status(uint8_t motor_id) {
    if (motor_id >= BLDC_COUNT) {
        return NULL;
    }
    return &bldc_status[motor_id];
}

/**
 * @brief 更新指定BLDC电机的状态
 * @param motor_id 电机ID
 * @return bool 是否成功
 */
bool bldc_update_status(uint8_t motor_id) {
    if (motor_id >= BLDC_COUNT) {
        return false;
    }
    
    // 从PWM管理器获取当前状态
    bldc_status[motor_id].frequency = lib_pwm_hr_mgr_get_frequency(&bldc_mgr_instances[motor_id]);
    bldc_status[motor_id].duty_cycle = lib_pwm_hr_mgr_get_duty_cycle(&bldc_mgr_instances[motor_id]);
    bldc_status[motor_id].dead_time_ns = lib_pwm_hr_mgr_get_dead_time(&bldc_mgr_instances[motor_id]);
    bldc_status[motor_id].state = lib_pwm_hr_mgr_is_running(&bldc_mgr_instances[motor_id]) ? 
                                  BLDC_STATE_RUNNING : BLDC_STATE_STOPPED;
    
    return true;
}

/**
 * @brief BLDC参数管理器初始化
 */
void bldc_param_manager_init(void) {
    // 获取com模块中注册的BLDC参数并设置回调函数
    for (int i = 0; i < BLDC_COUNT; i++) {
        // 为每个电机的6个参数设置回调函数
        uint8_t base_id = 0x60 + i * 6; // 电机0从0x60开始，电机1从0x66开始，以此类推
        
        // 转速参数
        ParamInfo* speed_param = com_param_manager_get_param(base_id + 0);
        if (speed_param) {
            com_param_manager_set_read_callback(base_id + 0, bldc_param_read_callback, NULL);
            com_param_manager_set_write_callback(base_id + 0, bldc_param_write_callback, NULL);
        }
        
        // 频率参数
        ParamInfo* freq_param = com_param_manager_get_param(base_id + 1);
        if (freq_param) {
            com_param_manager_set_read_callback(base_id + 1, bldc_param_read_callback, NULL);
            com_param_manager_set_write_callback(base_id + 1, bldc_param_write_callback, NULL);
        }
        
        // 占空比参数
        ParamInfo* duty_param = com_param_manager_get_param(base_id + 2);
        if (duty_param) {
            com_param_manager_set_read_callback(base_id + 2, bldc_param_read_callback, NULL);
            com_param_manager_set_write_callback(base_id + 2, bldc_param_write_callback, NULL);
        }
        
        // 死区时间参数
        ParamInfo* deadtime_param = com_param_manager_get_param(base_id + 3);
        if (deadtime_param) {
            com_param_manager_set_read_callback(base_id + 3, bldc_param_read_callback, NULL);
            com_param_manager_set_write_callback(base_id + 3, bldc_param_write_callback, NULL);
        }
        
        // 方向参数
        ParamInfo* dir_param = com_param_manager_get_param(base_id + 4);
        if (dir_param) {
            com_param_manager_set_read_callback(base_id + 4, bldc_param_read_callback, NULL);
            com_param_manager_set_write_callback(base_id + 4, bldc_param_write_callback, NULL);
        }
        
        // 状态参数
        ParamInfo* status_param = com_param_manager_get_param(base_id + 5);
        if (status_param) {
            com_param_manager_set_read_callback(base_id + 5, bldc_param_read_callback, NULL);
            com_param_manager_set_write_callback(base_id + 5, bldc_param_write_callback, NULL);
        }
    }
    
    MODULE_LOG_INFO(&bldc_log_obj, "BLDC parameter callbacks registered successfully");
    MODULE_LOG_INFO(&bldc_log_obj, "BLDC parameter manager initialized");
}

/**
 * @brief BLDC参数读取
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数长度指针
 * @return bool 是否成功
 */
bool bldc_param_manager_read_param(uint8_t param_id, void* value, uint8_t* length) {
    if (param_id >= BLDC_PARAM_SUM || value == NULL || length == NULL) {
        return false;
    }
    
    bldc_param_read_callback(param_id, value, length, NULL);
    return (*length > 0);
}

/**
 * @brief BLDC参数写入
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数长度
 * @return bool 是否成功
 */
bool bldc_param_manager_write_param(uint8_t param_id, const void* value, uint8_t length) {
    if (param_id >= BLDC_PARAM_SUM || value == NULL) {
        return false;
    }
    
    bldc_param_write_callback(param_id, value, length, NULL);
    return true;
}
