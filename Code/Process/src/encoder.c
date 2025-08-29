/**
  ******************************************************************************
  * @file:    encoder.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 编码器模块实现文件
  ******************************************************************************
  */

#include "encoder.h"

#include "com.h"
#include "maintain.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "cmsis_os.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// 编码器控制任务属性
osThreadId_t encoder_taskHandle;
const osThreadAttr_t encoder_task_attributes = {
    .name = "encoder_task",
    .priority = (osPriority_t) osPriorityNormal4,
    .stack_size = 256 * 4
};

// 编码器模块日志实例
static st_uart_log encoder_log_obj;

// 日志等级变量（供com模块访问）
uint8_t encoder_log_level = LOG_LEVEL_INFO;
static bool encoder_log_level_changing = false;

// 编码器实例
static st_encoder encoder_instances[ENCODER_COUNT];
static st_encoder_manager encoder_mgr_instances[ENCODER_COUNT];

// 包装函数：将 struct encoder* 类型的函数转换为 void* 类型的函数
static void encoder_get_value_wrapper(void* encoder_ptr) {
    st_encoder_ptr ptr = (st_encoder_ptr)encoder_ptr;
    if (ptr && ptr->encoder_get_value) {
        ptr->encoder_get_value(ptr);
    }
}

static int32_t encoder_get_value_return_wrapper(void* encoder_ptr) {
    st_encoder_ptr ptr = (st_encoder_ptr)encoder_ptr;
    if (ptr && ptr->get_value_return) {
        return ptr->get_value_return(ptr);
    }
    return 0;
}

static uint8_t encoder_get_direction_wrapper(void* encoder_ptr) {
    st_encoder_ptr ptr = (st_encoder_ptr)encoder_ptr;
    if (ptr && ptr->get_direction) {
        return (uint8_t)ptr->get_direction(ptr);
    }
    return 0;
}

static uint8_t encoder_get_state_wrapper(void* encoder_ptr) {
    st_encoder_ptr ptr = (st_encoder_ptr)encoder_ptr;
    if (ptr && ptr->get_state) {
        return (uint8_t)ptr->get_state(ptr);
    }
    return 0;
}

static int encoder_start_wrapper(void* encoder_ptr, uint32_t channel) {
    st_encoder_ptr ptr = (st_encoder_ptr)encoder_ptr;
    if (ptr && ptr->start) {
        return ptr->start(ptr, channel);
    }
    return -1;
}

static int encoder_stop_wrapper(void* encoder_ptr, uint32_t channel) {
    st_encoder_ptr ptr = (st_encoder_ptr)encoder_ptr;
    if (ptr && ptr->stop) {
        return ptr->stop(ptr, channel);
    }
    return -1;
}

static void encoder_reset_wrapper(void* encoder_ptr) {
    st_encoder_ptr ptr = (st_encoder_ptr)encoder_ptr;
    if (ptr && ptr->reset) {
        ptr->reset(ptr);
    }
}

static void encoder_initialize_wrapper(void* encoder_ptr) {
    st_encoder_ptr ptr = (st_encoder_ptr)encoder_ptr;
    if (ptr && ptr->initialize) {
        ptr->initialize(ptr);
    }
}

static void encoder_configure_wrapper(void* encoder_ptr) {
    st_encoder_ptr ptr = (st_encoder_ptr)encoder_ptr;
    if (ptr && ptr->configure) {
        ptr->configure(ptr);
    }
}

// 编码器状态数组
static EncoderStatus encoder_status[ENCODER_COUNT];
static EncoderConfig encoder_config[ENCODER_COUNT];

// 编码器命令队列
static QueueHandle_t encoder_command_queue;
static SemaphoreHandle_t encoder_status_sem;

// 编码器状态检查定时器
static st_soft_time encoder_status_timer;

// 前向声明
static void encoder_log_level_write_callback(uint8_t param_id, const void* value, uint8_t length, void* user_data);

/**
 * @brief 编码器参数读取回调函数
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数长度指针
 * @param user_data 用户数据
 */
static void encoder_param_read_callback(uint8_t param_id, void* value, uint8_t* length, void* user_data) {
    switch (param_id) {
        case ENCODER_PARAM_AXIS_X_POSITION:
            *((int32_t*)value) = encoder_status[ENCODER_AXIS_X].position;
            *length = sizeof(int32_t);
            break;

        case ENCODER_PARAM_AXIS_X_STATUS:
            *((uint8_t*)value) = encoder_status[ENCODER_AXIS_X].running ? 1 : 0;
            *length = sizeof(uint8_t);
            break;
        default:
            *length = 0;
            break;
    }
}

/**
 * @brief 编码器参数写入回调函数
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数长度
 * @param user_data 用户数据
 */
static void encoder_param_write_callback(uint8_t param_id, const void* value, uint8_t length, void* user_data) {
    // 编码器参数通常是只读的，这里暂时不实现写入逻辑
}

/**
 * @brief 编码器状态检查回调函数
 * @param ptr 定时器指针
 */
static void encoder_status_check_callback(void* ptr) {
    // 更新所有编码器的状态
    for (int i = 0; i < ENCODER_COUNT; i++) {
        // 屏蔽原来的所有代码
        /*
        // 无论是否运行都更新数据，确保能读取到编码器值
        if (encoder_update_data(i)) {
            // 如果编码器正在运行，更新运行状态
            if (encoder_status[i].running) {
                // 检查编码器是否仍在工作
                if (lib_encoder_mgr_get_state(&encoder_mgr_instances[i]) != ENCODER_STATE_RUNNING) {
                    encoder_status[i].running = false;
                    MODULE_LOG_WARN(&encoder_log_obj, "Encoder axis %d stopped unexpectedly", i);
                }
            }
            
            // 记录总脉冲数变化
            int32_t current_position = encoder_status[i].position;
            if (current_position != 0) {
                encoder_status[i].total_pulses += abs(current_position);
            }
        }
        */
        
        // 新增：直接获取并打印编码器的原始计数值
        int32_t raw_count = encoder_mgr_instances[i].get_value_return(encoder_mgr_instances[i].encoder_ptr);
        MODULE_LOG_INFO_FROM_ISR(&encoder_log_obj, "Encoder axis %d raw count: %ld", i, raw_count);
    }
}

/**
 * @brief 初始化编码器实例
 * @return bool 初始化是否成功
 */
static bool encoder_instances_init(void) {
    // 配置编码器到定时器的映射
    // 使用TIM3作为编码器接口（与main.c中的硬件初始化一致）
    
    // 创建编码器实例
    if (drv_encoder_create(&encoder_instances[ENCODER_AXIS_X], Encoder0) != ENCODER_ERROR_NONE) {
        st_encoderErrorDetail error = drv_encoder_get_last_error();
        MODULE_LOG_ERROR(&encoder_log_obj, "Failed to create encoder: error code %d", error.code);
        return false;
    }
    
    // 配置编码器管理器
    for (int i = 0; i < ENCODER_COUNT; i++) {
        st_encoder_manager_config config = {
            .id = i,
            .encoder_ptr = &encoder_instances[i],
            .get_value = encoder_get_value_wrapper,
            .get_value_return = encoder_get_value_return_wrapper,
            .get_direction = encoder_get_direction_wrapper,
            .get_state = encoder_get_state_wrapper,
            .start = encoder_start_wrapper,
            .stop = encoder_stop_wrapper,
            .reset = encoder_reset_wrapper,
            .initialize = encoder_initialize_wrapper,
            .configure = encoder_configure_wrapper
        };
        
        // 配置编码器管理器（该函数返回void）
        lib_encoder_mgr_configure(&encoder_mgr_instances[i], &config);
        
        // 检查配置是否成功（通过检查状态）
        if (encoder_mgr_instances[i].state != ENCODER_MGR_STATE_INITIALIZED) {
            MODULE_LOG_ERROR(&encoder_log_obj, "Failed to configure encoder manager %d", i);
            return false;
        }
    }
    
    MODULE_LOG_INFO(&encoder_log_obj, "Encoder instances initialized: %d encoders", ENCODER_COUNT);
    return true;
}

/**
 * @brief 编码器任务函数
 * @param argument 任务参数
 */
static void encoder_task_func(void* argument) {
    EncoderCommand cmd;
    
    while (1) {
        // 从命令队列接收命令
        if (xQueueReceive(encoder_command_queue, &cmd, portMAX_DELAY) == pdTRUE) {
            // 处理编码器命令
            switch (cmd.cmd_type) {
                case ENCODER_CMD_START:
                    if (cmd.axis_id < ENCODER_COUNT) {
                        encoder_start_axis(cmd.axis_id);
                    }
                    break;
                case ENCODER_CMD_STOP:
                    if (cmd.axis_id < ENCODER_COUNT) {
                        encoder_stop_axis(cmd.axis_id);
                    }
                    break;
                case ENCODER_CMD_RESET:
                    if (cmd.axis_id < ENCODER_COUNT) {
                        encoder_reset_axis(cmd.axis_id);
                    }
                    break;
                case ENCODER_CMD_SET_POSITION:
                    if (cmd.axis_id < ENCODER_COUNT) {
                        encoder_set_position(cmd.axis_id, cmd.position);
                    }
                    break;
                case ENCODER_CMD_GET_STATUS:
                    if (cmd.axis_id < ENCODER_COUNT) {
                        encoder_update_data(cmd.axis_id);
                    }
                    break;
                default:
                    MODULE_LOG_WARN(&encoder_log_obj, "Unknown encoder command: %d", cmd.cmd_type);
                    break;
            }
        }
    }
}

/**
 * @brief 编码器任务初始化
 */
void encoder_task_init(void) {
    // 配置encoder模块的日志系统
    encoder_log_obj.uart_dma_ptr = get_maintain_uart_instance();
    encoder_log_obj.send = drv_uart_send_impl;
    encoder_log_obj.register_tx_complete_callback = drv_uart_register_tx_complete_callback_impl;
    lib_uart_log_init(&encoder_log_obj, "ENCODER", encoder_log_level);
    
    // 注册日志等级参数的回调函数
    com_param_manager_set_write_callback(0x33, encoder_log_level_write_callback, NULL);
    
    // MODULE_LOG_INFO(&encoder_log_obj, "Initializing encoder module...");
    
    // 初始化编码器状态
    for (int i = 0; i < ENCODER_COUNT; i++) {
        encoder_status[i].axis_id = i;
        encoder_status[i].running = false;
        encoder_status[i].position = 0;
        encoder_status[i].position_mm = 0.0f;
        encoder_status[i].direction = 0;
        encoder_status[i].total_pulses = 0;
        
        // 初始化编码器配置
        encoder_config[i].axis_id = i;
        encoder_config[i].pulse_per_mm = 800.0f;  // 每毫米800个脉冲（原来200 * 4倍分辨率）
        encoder_config[i].max_position = 1000000;  // 最大位置
        encoder_config[i].min_position = 0;        // 最小位置

        encoder_config[i].enable_limit_switch = false;
    }
    
    // 初始化编码器实例
    if (!encoder_instances_init()) {
        MODULE_LOG_ERROR(&encoder_log_obj, "Encoder instances initialization failed");
        return;
    }
    
    // 创建命令队列
    encoder_command_queue = xQueueCreate(10, sizeof(EncoderCommand));
    if (encoder_command_queue == NULL) {
        MODULE_LOG_ERROR(&encoder_log_obj, "Encoder Command Queue Creation Failed");
        return;
    }
    
    // 创建状态信号量
    encoder_status_sem = xSemaphoreCreateBinary();
    if (encoder_status_sem == NULL) {
        MODULE_LOG_ERROR(&encoder_log_obj, "Encoder Status Semaphore Creation Failed");
        return;
    }
    
    // 初始化状态检查定时器
    encoder_status_timer.SoftTime_id = SoftTime3; 
    drv_timer_countdown_create(&encoder_status_timer);
    encoder_status_timer.setr_argument(&encoder_status_timer, PeriodicMode, 100); // 100ms检查一次
    encoder_status_timer.setr_call_back(&encoder_status_timer, encoder_status_check_callback, NULL);
    encoder_status_timer.start(&encoder_status_timer);
    
    // 创建编码器任务
    encoder_taskHandle = osThreadNew(encoder_task_func, NULL, &encoder_task_attributes);
    if (encoder_taskHandle == NULL) {
        MODULE_LOG_ERROR(&encoder_log_obj, "Encoder Task Creation Failed");
        return;
    }
    
    // 初始化编码器参数管理器
    encoder_param_manager_init();
    
    // 自动启动编码器并开始数据采集
    if (encoder_start_axis(ENCODER_AXIS_X)) {
        // MODULE_LOG_INFO(&encoder_log_obj, "Encoder axis %d auto-started successfully", ENCODER_AXIS_X);
    } else {
        MODULE_LOG_WARN(&encoder_log_obj, "Failed to auto-start encoder axis %d", ENCODER_AXIS_X);
    }
    
    // MODULE_LOG_INFO(&encoder_log_obj, "Encoder Task Initialization Completed");
}

/**
 * @brief 编码器任务反初始化
 */
void encoder_task_deinit(void) {
    // 停止所有编码器
    for (int i = 0; i < ENCODER_COUNT; i++) {
        encoder_stop_axis(i);
    }
    
    // 删除任务
    if (encoder_taskHandle != NULL) {
        osThreadTerminate(encoder_taskHandle);
        encoder_taskHandle = NULL;
    }
    
    // 删除队列和信号量
    if (encoder_command_queue != NULL) {
        vQueueDelete(encoder_command_queue);
        encoder_command_queue = NULL;
    }
    
    if (encoder_status_sem != NULL) {
        vSemaphoreDelete(encoder_status_sem);
        encoder_status_sem = NULL;
    }
    
    // MODULE_LOG_INFO(&encoder_log_obj, "Encoder module deinitialized");
}

/**
 * @brief 启动指定轴的编码器
 * @param axis_id 轴ID
 * @return bool 是否成功
 */
bool encoder_start_axis(uint8_t axis_id) {
    if (axis_id >= ENCODER_COUNT) {
        MODULE_LOG_ERROR(&encoder_log_obj, "Invalid axis ID: %d", axis_id);
        return false;
    }
    
    // 检查编码器管理器是否已初始化
    if (!encoder_mgr_instances[axis_id].encoder_ptr) {
        MODULE_LOG_ERROR(&encoder_log_obj, "Encoder manager %d not initialized", axis_id);
        return false;
    }
    
    // 启动编码器
    if (lib_encoder_mgr_start_encoder(&encoder_mgr_instances[axis_id], 0)) {  // 参数不再重要，因为底层会分别启动
        encoder_status[axis_id].running = true;
        
        // 立即更新一次数据
        encoder_update_data(axis_id);
        
        // MODULE_LOG_INFO(&encoder_log_obj, "Encoder axis %d started successfully", axis_id);
        //         MODULE_LOG_INFO(&encoder_log_obj, "Initial position: %ld",
        //                encoder_status[axis_id].position);
        return true;
    }
    
    MODULE_LOG_ERROR(&encoder_log_obj, "Failed to start encoder axis %d", axis_id);
    return false;
}

/**
 * @brief 停止指定轴的编码器
 * @param axis_id 轴ID
 * @return bool 是否成功
 */
bool encoder_stop_axis(uint8_t axis_id) {
    if (axis_id >= ENCODER_COUNT) {
        return false;
    }
    
    if (lib_encoder_mgr_stop_encoder(&encoder_mgr_instances[axis_id], 0)) {  // 参数不再重要，因为底层会分别停止
        encoder_status[axis_id].running = false;
        MODULE_LOG_INFO(&encoder_log_obj, "Encoder axis %d stopped", axis_id);
        return true;
    }
    
    MODULE_LOG_ERROR(&encoder_log_obj, "Failed to stop encoder axis %d", axis_id);
    return false;
}

/**
 * @brief 重置指定轴的编码器
 * @param axis_id 轴ID
 * @return bool 是否成功
 */
bool encoder_reset_axis(uint8_t axis_id) {
    if (axis_id >= ENCODER_COUNT) {
        return false;
    }
    
    if (lib_encoder_mgr_reset_encoder(&encoder_mgr_instances[axis_id])) {
        encoder_status[axis_id].position = 0;
        encoder_status[axis_id].position_mm = 0.0f;
        encoder_status[axis_id].total_pulses = 0;
        MODULE_LOG_INFO(&encoder_log_obj, "Encoder axis %d reset", axis_id);
        return true;
    }
    
    MODULE_LOG_ERROR(&encoder_log_obj, "Failed to reset encoder axis %d", axis_id);
    return false;
}

/**
 * @brief 设置指定轴的位置
 * @param axis_id 轴ID
 * @param position 位置值
 * @return bool 是否成功
 */
bool encoder_set_position(uint8_t axis_id, int32_t position) {
    if (axis_id >= ENCODER_COUNT) {
        return false;
    }
    
    encoder_status[axis_id].position = position;
    encoder_status[axis_id].position_mm = (float)position / encoder_config[axis_id].pulse_per_mm;
    
    MODULE_LOG_INFO(&encoder_log_obj, "Encoder axis %d position set to %ld", axis_id, position);
    return true;
}

/**
 * @brief 获取指定轴的状态
 * @param axis_id 轴ID
 * @return EncoderStatus* 状态指针，失败返回NULL
 */
EncoderStatus* encoder_get_status(uint8_t axis_id) {
    if (axis_id >= ENCODER_COUNT) {
        return NULL;
    }
    return &encoder_status[axis_id];
}

/**
 * @brief 更新指定轴的数据
 * @param axis_id 轴ID
 * @return bool 是否成功
 */
bool encoder_update_data(uint8_t axis_id) {
    if (axis_id >= ENCODER_COUNT) {
        return false;
    }
    
    if (lib_encoder_mgr_update_data(&encoder_mgr_instances[axis_id])) {
        // 更新状态数据
        encoder_status[axis_id].position = lib_encoder_mgr_get_position(&encoder_mgr_instances[axis_id]);
        encoder_status[axis_id].direction = lib_encoder_mgr_get_direction(&encoder_mgr_instances[axis_id]);
        
        // 计算毫米位置
        encoder_status[axis_id].position_mm = (float)encoder_status[axis_id].position / encoder_config[axis_id].pulse_per_mm;
        
        return true;
    }
    
    return false;
}

/**
 * @brief 编码器参数管理器初始化
 */
void encoder_param_manager_init(void) {
    // 获取com模块中注册的编码器参数
    ParamInfo* encoder_x_position_param = com_param_manager_get_param(ENCODER_PARAM_AXIS_X_POSITION);
    ParamInfo* encoder_x_status_param = com_param_manager_get_param(ENCODER_PARAM_AXIS_X_STATUS);
    
    if (encoder_x_position_param && encoder_x_status_param) {
        // 设置读回调函数，使com模块能够读取编码器的实时数据
        com_param_manager_set_read_callback(ENCODER_PARAM_AXIS_X_POSITION, encoder_param_read_callback, NULL);
        com_param_manager_set_read_callback(ENCODER_PARAM_AXIS_X_STATUS, encoder_param_read_callback, NULL);
        
        // MODULE_LOG_INFO(&encoder_log_obj, "Encoder parameter callbacks registered successfully");
    } else {
        MODULE_LOG_ERROR(&encoder_log_obj, "Failed to get encoder parameters from com module");
    }
    
    // MODULE_LOG_INFO(&encoder_log_obj, "Encoder parameter manager initialized");
}

/**
 * @brief 编码器参数读取
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数长度指针
 * @return bool 是否成功
 */
bool encoder_param_manager_read_param(uint8_t param_id, void* value, uint8_t* length) {
    if (param_id >= ENCODER_PARAM_SUM || value == NULL || length == NULL) {
        return false;
    }
    
    encoder_param_read_callback(param_id, value, length, NULL);
    return (*length > 0);
}

/**
 * @brief 编码器参数写入
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数长度
 * @return bool 是否成功
 */
bool encoder_param_manager_write_param(uint8_t param_id, const void* value, uint8_t length) {
    if (param_id >= ENCODER_PARAM_SUM || value == NULL) {
        return false;
    }
    
    encoder_param_write_callback(param_id, value, length, NULL);
    return true;
}

/**
 * @brief 编码器日志等级写入回调函数
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数长度
 * @param user_data 用户数据指针
 */
static void encoder_log_level_write_callback(uint8_t param_id, 
                                            const void* value, 
                                            uint8_t length, 
                                            void* user_data) {
                                                
    if (value && length == sizeof(uint8_t)) {
        uint8_t new_level = *((uint8_t*)value);
        // 安全地更新日志等级
        encoder_log_level_changing = true;
        osDelay(5);  // 短暂延迟确保稳定
        lib_uart_log_set_level(&encoder_log_obj, (log_level_t)new_level);
        osDelay(5);  // 额外延迟
        encoder_log_level_changing = false;
    }
}
