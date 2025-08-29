/**
  ******************************************************************************
  * @file:    power.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "power.h"
#include "lib_adc_tim_dma.h"
#include "drv_adc_tim_dma.h"
#include "drv_timer_countdown.h"
#include "lib_uart_log.h"
#include "maintain.h"
#include "com.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "cmsis_os.h"
#include "stm32g4xx_hal.h"

/* 私有宏定义 */
#define POWER_TASK_STACK_SIZE     512
#define POWER_TASK_PRIORITY      3
#define POWER_QUEUE_SIZE         10
#define POWER_SAMPLE_FREQ_HZ     1000 // 1000Hz采样频率
#define POWER_ADC_ID             1    // 使用AdcTim1
#define POWER_CHANNEL_MASK       ((1 << POWER_ADC_VOLTAGE_IN_CHANNEL) | (1 << POWER_ADC_CURRENT_CHANNEL))

/* 私有类型定义 */
typedef struct {
    TaskHandle_t task_handle;
    QueueHandle_t command_queue;
    SemaphoreHandle_t status_sem;
    st_soft_time sample_timer;
    st_soft_time protection_timer;
    st_adc_tim_dma_lib adc_lib;  // 使用库层实例
    bool is_initialized;
    bool monitoring_enabled;
    bool protection_enabled;
} PowerModule;

/* 私有变量 */
static PowerModule power_module = {0};
static st_uart_log power_log_obj = {0};
uint8_t power_log_level = LOG_LEVEL_INFO;

// 全局变量 - 供com模块访问
uint8_t power_monitoring_enabled = 1;  // 默认启用监控
uint8_t power_protection_enabled = 1;  // 默认启用保护

// 参数变量 - 全局定义，供com模块访问
float power_input_voltage_high_threshold = 60.0f;     // 输入电压上限阈值 (V)
float power_input_voltage_low_threshold = 40.0f;      // 输入电压下限阈值 (V)
float power_input_current_high_threshold = 15.0f;     // 输入电流上限阈值 (A)
float power_output_voltage_high_threshold = 58.0f;    // 输出电压上限阈值 (V)
float power_output_voltage_low_threshold = 42.0f;     // 输出电压下限阈值 (V)
float power_output_current_high_threshold = 15.0f;    // 输出电流上限阈值 (A)
float power_temperature_high_threshold = 70.0f;       // 温度上限阈值 (°C)
float power_efficiency_min_threshold = 80.0f;         // 最低效率阈值 (%)

// POWER状态和配置
static PowerStatus power_status = {0};
static PowerConfig power_config = {0};

// ADC原始数据
static uint16_t voltage_raw = 0;
static uint16_t current_raw = 0;

// 校准参数
static float voltage_calibration_factor = 1.0f;
static float current_calibration_factor = 1.0f;
static float voltage_offset = 0.0f;
static float current_offset = 0.0f;

/* 私有函数声明 */
static void power_task_function(void* pvParameters);
static void power_sample_timer_callback(void* user_data);
static void power_protection_timer_callback(void* user_data);
static void power_adc_data_ready_callback(uint16_t* data, uint32_t length, void* user_data);
static void power_adc_error_callback(uint32_t error_code, void* user_data);
static bool power_create_adc_instance(void);
static void power_update_measurements(void);
static void power_check_protection(void);
static void power_process_command(PowerCommand* cmd);
static void power_trigger_protection(PowerProtectionType protection_type);

// 包装函数，用于类型转换
static void power_adc_create_wrapper(void* adc_ptr, uint8_t adc_id, void* timer, uint32_t trigger_freq_hz) {
    drv_adc_tim_dma_create_impl(adc_ptr, (et_AdcTimDma_id)adc_id, (TIM_TypeDef*)timer, trigger_freq_hz);
}

/**
 * @brief POWER模块任务初始化
 */
void power_task_init(void) {
    // 初始化日志
    power_log_obj.log_level = power_log_level;
    
    MODULE_LOG_INFO(&power_log_obj, "POWER模块任务初始化开始");
    
    // 硬件初始化
    if (!power_hw_init()) {
        MODULE_LOG_ERROR(&power_log_obj, "POWER模块硬件初始化失败");
        return;
    }
    
    // 创建ADC实例
    if (!power_create_adc_instance()) {
        MODULE_LOG_ERROR(&power_log_obj, "POWER模块ADC实例创建失败");
        return;
    }
    
    // 创建命令队列
    power_module.command_queue = xQueueCreate(POWER_QUEUE_SIZE, sizeof(PowerCommand));
    if (!power_module.command_queue) {
        MODULE_LOG_ERROR(&power_log_obj, "POWER模块命令队列创建失败");
        return;
    }
    
    // 创建状态信号量
    power_module.status_sem = xSemaphoreCreateBinary();
    if (!power_module.status_sem) {
        MODULE_LOG_ERROR(&power_log_obj, "POWER模块状态信号量创建失败");
        return;
    }
    
    // 初始化软件定时器
    power_module.sample_timer.SoftTime_id = SoftTime2;
    drv_timer_countdown_create(&power_module.sample_timer);
    power_module.sample_timer.setr_argument(&power_module.sample_timer, PeriodicMode, 100); // 100ms周期，用于状态更新
    power_module.sample_timer.setr_call_back(&power_module.sample_timer, power_sample_timer_callback, &power_module);
    
    power_module.protection_timer.SoftTime_id = SoftTime3;
    drv_timer_countdown_create(&power_module.protection_timer);
    power_module.protection_timer.setr_argument(&power_module.protection_timer, PeriodicMode, 10); // 10ms周期
    power_module.protection_timer.setr_call_back(&power_module.protection_timer, power_protection_timer_callback, &power_module);
    
    // 创建POWER任务
    BaseType_t result = xTaskCreate(
        power_task_function,
        "power_task",
        POWER_TASK_STACK_SIZE,
        NULL,
        POWER_TASK_PRIORITY,
        &power_module.task_handle
    );
    
    if (result != pdPASS) {
        MODULE_LOG_ERROR(&power_log_obj, "POWER模块任务创建失败");
        return;
    }
    
    // 启动定时器
    power_module.sample_timer.start(&power_module.sample_timer);
    power_module.protection_timer.start(&power_module.protection_timer);
    
    power_module.is_initialized = true;
    power_module.monitoring_enabled = true;
    power_module.protection_enabled = true;
    
    MODULE_LOG_INFO(&power_log_obj, "POWER模块任务初始化完成");
}

/**
 * @brief POWER模块硬件初始化
 * @return bool 返回true表示成功，false表示失败
 */
bool power_hw_init(void) {
    // 注意：硬件初始化已经在main.c中通过drv_adc_tim_dma_hw_init完成
    // 这里只需要验证硬件是否可用
    MODULE_LOG_INFO(&power_log_obj, "POWER模块硬件初始化验证");
    return true;
}

/**
 * @brief 创建ADC实例
 * @return bool 返回true表示成功，false表示失败
 */
static bool power_create_adc_instance(void) {
    // 初始化库层实例
    st_adc_tim_dma_lib_ptr lib_ptr = &power_module.adc_lib;
    if (!lib_adc_tim_dma_init(&lib_ptr, POWER_ADC_ID, POWER_SAMPLE_FREQ_HZ, POWER_CHANNEL_MASK)) {
        MODULE_LOG_ERROR(&power_log_obj, "POWER模块ADC库实例初始化失败");
        return false;
    }
    
    // 设置驱动层函数指针
    if (!lib_adc_tim_dma_set_driver_functions(
        &power_module.adc_lib,
        power_adc_create_wrapper,
        drv_adc_tim_dma_init_impl,
        drv_adc_tim_dma_enable_channel_impl,
        drv_adc_tim_dma_register_conversion_complete_callback_impl,
        drv_adc_tim_dma_register_error_callback_impl,
        drv_adc_tim_dma_start_sampling_impl,
        drv_adc_tim_dma_stop_sampling_impl,
        drv_adc_tim_dma_get_buffer_impl,
        drv_adc_tim_dma_is_sampling_complete_impl,
        drv_adc_tim_dma_set_trigger_frequency_impl
    )) {
        MODULE_LOG_ERROR(&power_log_obj, "POWER模块驱动层函数指针设置失败");
        return false;
    }
    
    // 注册回调函数
    lib_adc_tim_dma_register_data_ready_callback(&power_module.adc_lib, power_adc_data_ready_callback, &power_module);
    lib_adc_tim_dma_register_error_callback(&power_module.adc_lib, power_adc_error_callback, &power_module);
    
    // 启动硬件定时器触发的ADC采样
    // 注意：这是初始化时启动硬件定时器，之后硬件定时器会自动持续触发
    if (!lib_adc_tim_dma_start_sampling(&power_module.adc_lib)) {
        MODULE_LOG_ERROR(&power_log_obj, "POWER模块ADC采样启动失败");
        return false;
    }
    
    MODULE_LOG_INFO(&power_log_obj, "POWER模块ADC实例创建成功");
    return true;
}

/**
 * @brief 初始化POWER配置
 */




/**
 * @brief 处理POWER命令
 * @param cmd 命令指针
 */
static void power_process_command(PowerCommand* cmd) {
    if (!cmd) {
        return;
    }
    
    switch (cmd->cmd_type) {
        case POWER_CMD_ENABLE_MONITORING:
            power_enable_monitoring(cmd->enable);
            break;
            
        case POWER_CMD_DISABLE_MONITORING:
            power_enable_monitoring(false);
            break;
            
        case POWER_CMD_ENABLE_PROTECTION:
            power_enable_protection(cmd->enable);
            break;
            
        case POWER_CMD_DISABLE_PROTECTION:
            power_enable_protection(false);
            break;
            
        case POWER_CMD_RESET_PROTECTION:
            power_status.state = POWER_STATE_NORMAL;
            power_status.protection_flags = 0;
            power_module.monitoring_enabled = true;
            // 硬件定时器已经负责ADC采样，不需要手动启动
            break;
            
        case POWER_CMD_SET_POWER_MODE:
            // 设置电源模式
            break;
            
        case POWER_CMD_ENABLE_POWER_SAVE:
            // 启用省电模式
            break;
            
        case POWER_CMD_CALIBRATE_ADC:
            // 校准ADC
            break;
            
        default:
            MODULE_LOG_WARN(&power_log_obj, "未知的POWER命令: %d", cmd->cmd_type);
            break;
    }
}

/**
 * @brief 更新测量值
 * @details 此函数由硬件定时器触发的ADC转换完成回调函数调用
 *          硬件定时器以1000Hz频率持续触发ADC采样，DMA自动传输数据
 */
static void power_update_measurements(void) {
    // 检查是否有新数据（由硬件定时器触发的ADC转换产生）
    if (!lib_adc_tim_dma_has_new_data(&power_module.adc_lib)) {
        return;
    }
    
    // 获取ADC缓冲区（硬件定时器持续采样的数据）
    uint16_t data_buffer[4];
    uint32_t data_length = lib_adc_tim_dma_get_latest_data(&power_module.adc_lib, data_buffer, 4);
    if (data_length == 0) {
        return;
    }
    
    // 转换ADC原始值为实际值
    voltage_raw = data_buffer[POWER_ADC_VOLTAGE_IN_CHANNEL];
    current_raw = data_buffer[POWER_ADC_CURRENT_CHANNEL];
    
    // 计算功率
    power_status.input_power = (float)voltage_raw * voltage_calibration_factor + voltage_offset;
    power_status.output_power = (float)current_raw * current_calibration_factor + current_offset;
    
    // 更新状态
    power_status.input_voltage = (float)voltage_raw * voltage_calibration_factor + voltage_offset;
    power_status.input_current = (float)current_raw * current_calibration_factor + current_offset;
    power_status.output_voltage = (float)voltage_raw * voltage_calibration_factor + voltage_offset;
    power_status.output_current = (float)current_raw * current_calibration_factor + current_offset;
    
    // 计算效率
    if (power_status.input_power > 0) {
        power_status.total_efficiency = (power_status.output_power / power_status.input_power) * 100.0f;
    } else {
        power_status.total_efficiency = 0.0f;
    }
    
    // 更新运行时间
    power_status.runtime_hours++;
}

/**
 * @brief 计算POWER效率
 */


/**
 * @brief 检查保护条件
 */
static void power_check_protection(void) {
    if (!power_module.protection_enabled) {
        return;
    }
    
    // 检查输入电压
    if (power_status.input_voltage > power_input_voltage_high_threshold) {
        power_trigger_protection(POWER_PROTECTION_OVERVOLTAGE);
    } else if (power_status.input_voltage < power_input_voltage_low_threshold) {
        power_trigger_protection(POWER_PROTECTION_UNDERVOLTAGE);
    }
    
    // 检查输入电流
    if (power_status.input_current > power_input_current_high_threshold) {
        power_trigger_protection(POWER_PROTECTION_OVERCURRENT);
    }
    
    // 检查输出电压
    if (power_status.output_voltage > power_output_voltage_high_threshold) {
        power_trigger_protection(POWER_PROTECTION_OVERVOLTAGE);
    } else if (power_status.output_voltage < power_output_voltage_low_threshold) {
        power_trigger_protection(POWER_PROTECTION_UNDERVOLTAGE);
    }
    
    // 检查输出电流
    if (power_status.output_current > power_output_current_high_threshold) {
        power_trigger_protection(POWER_PROTECTION_OVERCURRENT);
    }
    
    // 检查温度
    if (power_status.temperature > power_temperature_high_threshold) {
        power_trigger_protection(POWER_PROTECTION_OVERTEMPERATURE);
    }
    
    // 检查效率
    if (power_status.total_efficiency < power_efficiency_min_threshold) {
        power_trigger_protection(POWER_PROTECTION_EFFICIENCY_LOW);
    }
}

/**
 * @brief 触发保护
 * @param protection_type 保护类型
 */
static void power_trigger_protection(PowerProtectionType protection_type) {
    MODULE_LOG_WARN(&power_log_obj, "POWER保护触发: %d", protection_type);
    
    // 设置保护状态
    power_status.state = POWER_STATE_FAULT;
    power_status.protection_flags |= (1 << protection_type);
    
    // 停止监控
    power_module.monitoring_enabled = false;
    lib_adc_tim_dma_stop_sampling(&power_module.adc_lib);
    
    // 这里可以添加具体的保护动作，如关闭输出、报警等
}

/**
 * @brief 采样定时器回调函数
 * @param user_data 用户数据指针
 * @details 此定时器每100ms触发一次，用于状态更新和统计
 *          硬件定时器以1000Hz频率负责ADC采样，此软件定时器不参与ADC控制
 */
static void power_sample_timer_callback(void* user_data) {
    if (power_module.monitoring_enabled) {
        // 硬件定时器已经负责ADC采样，这里做其他周期性工作
        // 例如：状态统计、数据记录、性能监控等
        
        // 更新运行时间统计（每100ms增加0.0000278小时）
        // power_status.runtime_hours += 0.0000278f; // 可选：更精确的时间统计
        
        // 可以在这里添加其他周期性任务
        // 如：数据记录、状态报告、性能分析等
    }
}

/**
 * @brief 保护检查定时器回调函数
 * @param user_data 用户数据指针
 */
static void power_protection_timer_callback(void* user_data) {
    // 检查保护条件
    if (power_module.protection_enabled) {
        power_check_protection();
    }
}

/**
 * @brief ADC数据就绪回调函数
 * @param data ADC数据指针
 * @param length 数据长度
 * @param user_data 用户数据指针
 */
static void power_adc_data_ready_callback(uint16_t* data, uint32_t length, void* user_data) {
    // 更新测量值
    power_update_measurements();
}

/**
 * @brief ADC错误回调函数
 * @param error_code 错误代码
 * @param user_data 用户数据指针
 */
static void power_adc_error_callback(uint32_t error_code, void* user_data) {
    MODULE_LOG_ERROR(&power_log_obj, "ADC错误: %lu", error_code);
    
    // 增加错误计数
    power_status.channels[0].error_count++;
}

/**
 * @brief POWER任务主函数
 * @param pvParameters 任务参数
 */
static void power_task_function(void* pvParameters) {
    MODULE_LOG_INFO(&power_log_obj, "POWER任务启动");
    
    // 主任务循环
    for (;;) {
        // 处理命令队列
        PowerCommand cmd;
        if (xQueueReceive(power_module.command_queue, &cmd, pdMS_TO_TICKS(100)) == pdTRUE) {
            power_process_command(&cmd);
        }
        
        // 更新状态信号量
        xSemaphoreGive(power_module.status_sem);
        
        // 任务延时
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/**
 * @brief POWER监控任务函数
 */
void power_monitor_task_func(void *argument) {
    MODULE_LOG_INFO(&power_log_obj, "POWER monitor task started");
    
    // 启动保护检查定时器
    // power_protection_timer.start(&power_protection_timer); // 移除旧的定时器
    
    // 监控任务循环
    for (;;) {
        // 等待状态信号量
        if (xSemaphoreTake(power_module.status_sem, pdMS_TO_TICKS(1000)) == pdTRUE) {
            // 检查保护条件
            if (power_module.protection_enabled) {
                power_check_protection();
            }
        }
        
        // 任务延时
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

/**
 * @brief 发送POWER命令
 * @param cmd 命令指针
 * @return bool 返回true表示成功，false表示失败
 */
bool power_send_command(PowerCommand* cmd) {
    if (!cmd || !power_module.command_queue) {
        return false;
    }
    
    return xQueueSend(power_module.command_queue, cmd, pdMS_TO_TICKS(100)) == pdTRUE;
}

/**
 * @brief 启用/禁用POWER监控
 * @param enable true表示启用，false表示禁用
 * @return bool 返回true表示成功，false表示失败
 */
bool power_enable_monitoring(bool enable) {
    power_module.monitoring_enabled = enable;
    
    if (enable) {
        MODULE_LOG_INFO(&power_log_obj, "POWER监控已启用");
        // 硬件定时器已经负责ADC采样，不需要手动启动
    } else {
        MODULE_LOG_INFO(&power_log_obj, "POWER监控已禁用");
        // 硬件定时器持续采样，但可以通过回调函数控制数据处理
    }
    
    return true;
}

/**
 * @brief 启用/禁用POWER保护
 * @param enable true表示启用，false表示禁用
 * @return bool 返回true表示成功，false表示失败
 */
bool power_enable_protection(bool enable) {
    power_module.protection_enabled = enable;
    
    if (enable) {
        MODULE_LOG_INFO(&power_log_obj, "POWER保护已启用");
    } else {
        MODULE_LOG_INFO(&power_log_obj, "POWER保护已禁用");
    }
    
    return true;
}

/**
 * @brief 重置POWER保护
 * @return bool 返回true表示成功，false表示失败
 */
bool power_reset_protection(void) {
    power_status.state = POWER_STATE_NORMAL;
    power_status.protection_flags = 0;
    power_module.monitoring_enabled = true;
    // 硬件定时器已经负责ADC采样，不需要手动启动
    
    MODULE_LOG_INFO(&power_log_obj, "POWER保护已重置");
    return true;
}

/**
 * @brief 设置POWER模式
 * @param mode 电源模式
 * @return bool 返回true表示成功，false表示失败
 */
bool power_set_power_mode(uint8_t mode) {
    if (mode > POWER_MODE_STANDBY) {
        MODULE_LOG_ERROR(&power_log_obj, "无效的电源模式: %d", mode);
        return false;
    }
    
    // 根据模式设置不同的参数
    switch (mode) {
        case POWER_MODE_NORMAL:
            // 正常模式：标准性能，标准功耗
            power_config.enable_power_management = true;
            power_config.enable_auto_shutdown = false;
            MODULE_LOG_INFO(&power_log_obj, "POWER模式设置为: 正常模式");
            break;
            
        case POWER_MODE_ECO:
            // 经济模式：降低性能，节省功耗
            power_config.enable_power_management = true;
            power_config.enable_auto_shutdown = true;
            // 可以在这里调整ADC采样频率等参数
            MODULE_LOG_INFO(&power_log_obj, "POWER模式设置为: 经济模式");
            break;
            
        case POWER_MODE_HIGH_PERFORMANCE:
            // 高性能模式：最高性能，较高功耗
            power_config.enable_power_management = false;
            power_config.enable_auto_shutdown = false;
            MODULE_LOG_INFO(&power_log_obj, "POWER模式设置为: 高性能模式");
            break;
            
        case POWER_MODE_STANDBY:
            // 待机模式：最低功耗，基本功能
            power_config.enable_power_management = true;
            power_config.enable_auto_shutdown = true;
            // 可以在这里降低ADC采样频率
            MODULE_LOG_INFO(&power_log_obj, "POWER模式设置为: 待机模式");
            break;
            
        default:
            MODULE_LOG_ERROR(&power_log_obj, "未知的电源模式: %d", mode);
            return false;
    }
    
    // 更新状态
    power_status.state = POWER_STATE_NORMAL;
    
    return true;
}

/**
 * @brief 启用/禁用POWER省电模式
 * @param enable true表示启用，false表示禁用
 * @return bool 返回true表示成功，false表示失败
 */
bool power_enable_power_save(bool enable) {
    if (enable) {
        // 启用省电模式
        power_config.enable_power_management = true;
        power_config.enable_auto_shutdown = true;
        
        // 降低ADC采样频率以节省功耗
        if (power_module.adc_lib.set_trigger_frequency) {
            power_module.adc_lib.set_trigger_frequency(&power_module.adc_lib, 100); // 从1000Hz降到100Hz
            MODULE_LOG_INFO(&power_log_obj, "POWER省电模式已启用，ADC采样频率降至100Hz");
        } else {
            MODULE_LOG_WARN(&power_log_obj, "POWER省电模式启用，但ADC频率调整函数未设置");
        }
        
        // 设置状态
        power_status.state = POWER_STATE_NORMAL; // 使用正常状态，因为省电模式是配置层面的
        
    } else {
        // 禁用省电模式，恢复正常
        power_config.enable_power_management = false;
        power_config.enable_auto_shutdown = false;
        
        // 恢复ADC采样频率
        if (power_module.adc_lib.set_trigger_frequency) {
            power_module.adc_lib.set_trigger_frequency(&power_module.adc_lib, 1000); // 恢复到1000Hz
            MODULE_LOG_INFO(&power_log_obj, "POWER省电模式已禁用，ADC采样频率恢复至1000Hz");
        } else {
            MODULE_LOG_WARN(&power_log_obj, "POWER省电模式禁用，但ADC频率调整函数未设置");
        }
        
        // 设置状态
        power_status.state = POWER_STATE_NORMAL;
    }
    
    return true;
}

/**
 * @brief 校准POWER ADC
 * @return bool 返回true表示成功，false表示失败
 */
bool power_calibrate_adc(void) {
    MODULE_LOG_INFO(&power_log_obj, "开始POWER ADC校准...");
    
    // 获取多次采样值的平均值作为校准基准
    const int calibration_samples = 10;
    uint32_t voltage_sum = 0;
    uint32_t current_sum = 0;
    int valid_samples = 0;
    
    // 等待ADC稳定
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // 采集校准样本
    for (int i = 0; i < calibration_samples; i++) {
        uint16_t data_buffer[4];
        uint32_t data_length = lib_adc_tim_dma_get_latest_data(&power_module.adc_lib, data_buffer, 4);
        
        if (data_length > 0) {
            voltage_sum += data_buffer[POWER_ADC_VOLTAGE_IN_CHANNEL];
            current_sum += data_buffer[POWER_ADC_CURRENT_CHANNEL];
            valid_samples++;
        }
        
        vTaskDelay(pdMS_TO_TICKS(10)); // 等待10ms
    }
    
    if (valid_samples < calibration_samples / 2) {
        MODULE_LOG_ERROR(&power_log_obj, "ADC校准失败：有效样本数量不足");
        return false;
    }
    
    // 计算平均值
    uint16_t voltage_avg = voltage_sum / valid_samples;
    uint16_t current_avg = current_sum / valid_samples;
    
    // 计算校准因子（假设理想值：电压通道2048，电流通道2048）
    // 这里可以根据实际的硬件特性调整理想值
    voltage_calibration_factor = 2048.0f / (float)voltage_avg;
    current_calibration_factor = 2048.0f / (float)current_avg;
    
    // 计算偏移量
    voltage_offset = 0.0f; // 可以根据需要调整
    current_offset = 0.0f; // 可以根据需要调整
    
    MODULE_LOG_INFO(&power_log_obj, "POWER ADC校准完成");
    MODULE_LOG_INFO(&power_log_obj, "电压校准因子: %.4f, 电流校准因子: %.4f", 
                    voltage_calibration_factor, current_calibration_factor);
    
    return true;
}



// POWER状态查询函数

/**
 * @brief 获取POWER状态
 * @return PowerStatus* 返回POWER状态指针
 */
PowerStatus* power_get_status(void) {
    return &power_status;
}

/**
 * @brief 获取POWER配置
 * @return PowerConfig* 返回POWER配置指针
 */
PowerConfig* power_get_config(void) {
    return &power_config;
}

/**
 * @brief 设置POWER配置
 * @param config 配置指针
 * @return bool 返回true表示成功，false表示失败
 */
bool power_set_config(PowerConfig* config) {
    if (!config) {
        return false;
    }
    
    power_config = *config;
    
    // 更新全局参数
    power_input_voltage_high_threshold = config->input_voltage_high_threshold;
    power_input_voltage_low_threshold = config->input_voltage_low_threshold;
    power_input_current_high_threshold = config->input_current_high_threshold;
    power_output_voltage_high_threshold = config->output_voltage_high_threshold;
    power_output_voltage_low_threshold = config->output_voltage_low_threshold;
    power_output_current_high_threshold = config->output_current_high_threshold;
    power_temperature_high_threshold = config->temperature_high_threshold;
    power_efficiency_min_threshold = config->efficiency_min_threshold;
    
    MODULE_LOG_INFO(&power_log_obj, "POWER配置已更新");
    return true;
}





// POWER模块参数回调函数

/**
 * @brief POWER模块参数写入回调函数
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数值长度
 * @return bool 写入是否成功
 */
bool power_param_write_callback(uint8_t param_id, void* value, uint32_t length) {
    if (!value || length == 0) {
        return false;
    }
    
    switch (param_id) {
        case 0x90: // input_voltage_high_threshold
            if (length >= sizeof(float)) {
                power_input_voltage_high_threshold = *(float*)value;
                MODULE_LOG_INFO(&power_log_obj, "输入电压上限阈值设置为: %.2f V", power_input_voltage_high_threshold);
                return true;
            }
            break;
        case 0x91: // input_voltage_low_threshold
            if (length >= sizeof(float)) {
                power_input_voltage_low_threshold = *(float*)value;
                MODULE_LOG_INFO(&power_log_obj, "输入电压下限阈值设置为: %.2f V", power_input_voltage_low_threshold);
                return true;
            }
            break;
        case 0x92: // input_current_high_threshold
            if (length >= sizeof(float)) {
                power_input_current_high_threshold = *(float*)value;
                MODULE_LOG_INFO(&power_log_obj, "输入电流上限阈值设置为: %.2f A", power_input_current_high_threshold);
                return true;
            }
            break;
        case 0x93: // output_voltage_high_threshold
            if (length >= sizeof(float)) {
                power_output_voltage_high_threshold = *(float*)value;
                MODULE_LOG_INFO(&power_log_obj, "输出电压上限阈值设置为: %.2f V", power_output_voltage_high_threshold);
                return true;
            }
            break;
        case 0x94: // output_voltage_low_threshold
            if (length >= sizeof(float)) {
                power_output_voltage_low_threshold = *(float*)value;
                MODULE_LOG_INFO(&power_log_obj, "输出电压下限阈值设置为: %.2f V", power_output_voltage_low_threshold);
                return true;
            }
            break;
        case 0x95: // output_current_high_threshold
            if (length >= sizeof(float)) {
                power_output_current_high_threshold = *(float*)value;
                MODULE_LOG_INFO(&power_log_obj, "输出电流上限阈值设置为: %.2f A", power_output_current_high_threshold);
                return true;
            }
            break;
        case 0x96: // temperature_high_threshold
            if (length >= sizeof(float)) {
                power_temperature_high_threshold = *(float*)value;
                MODULE_LOG_INFO(&power_log_obj, "温度上限阈值设置为: %.2f °C", power_temperature_high_threshold);
                return true;
            }
            break;
        case 0x97: // efficiency_min_threshold
            if (length >= sizeof(float)) {
                power_efficiency_min_threshold = *(float*)value;
                MODULE_LOG_INFO(&power_log_obj, "最低效率阈值设置为: %.2f %%", power_efficiency_min_threshold);
                return true;
            }
            break;
        case 0x98: // enable_monitoring
            if (length >= sizeof(uint8_t)) {
                power_module.monitoring_enabled = *(uint8_t*)value;
                MODULE_LOG_INFO(&power_log_obj, "监控%s", power_module.monitoring_enabled ? "已启用" : "已禁用");
                return true;
            }
            break;
        case 0x99: // enable_protection
            if (length >= sizeof(uint8_t)) {
                power_module.protection_enabled = *(uint8_t*)value;
                MODULE_LOG_INFO(&power_log_obj, "保护%s", power_module.protection_enabled ? "已启用" : "已禁用");
                return true;
            }
            break;
        default:
            MODULE_LOG_WARN(&power_log_obj, "未知的参数ID: 0x%02X", param_id);
            return false;
    }
    
    return false;
}

/**
 * @brief POWER模块参数读取回调函数
 * @param param_id 参数ID
 * @param value 参数值指针
 * @param length 参数值长度
 * @return bool 读取是否成功
 */
bool power_param_read_callback(uint8_t param_id, void* value, uint32_t length) {
    if (!value || length == 0) {
        return false;
    }
    
    switch (param_id) {
        case 0x90: // input_voltage_high_threshold
            if (length >= sizeof(float)) {
                *(float*)value = power_input_voltage_high_threshold;
                return true;
            }
            break;
        case 0x91: // input_voltage_low_threshold
            if (length >= sizeof(float)) {
                *(float*)value = power_input_voltage_low_threshold;
                return true;
            }
            break;
        case 0x92: // input_current_high_threshold
            if (length >= sizeof(float)) {
                *(float*)value = power_input_current_high_threshold;
                return true;
            }
            break;
        case 0x93: // output_voltage_high_threshold
            if (length >= sizeof(float)) {
                *(float*)value = power_output_voltage_high_threshold;
                return true;
            }
            break;
        case 0x94: // output_voltage_low_threshold
            if (length >= sizeof(float)) {
                *(float*)value = power_output_voltage_low_threshold;
                return true;
            }
            break;
        case 0x95: // output_current_high_threshold
            if (length >= sizeof(float)) {
                *(float*)value = power_output_current_high_threshold;
                return true;
            }
            break;
        case 0x96: // temperature_high_threshold
            if (length >= sizeof(float)) {
                *(float*)value = power_temperature_high_threshold;
                return true;
            }
            break;
        case 0x97: // efficiency_min_threshold
            if (length >= sizeof(float)) {
                *(float*)value = power_efficiency_min_threshold;
                return true;
            }
            break;
        case 0x98: // enable_monitoring
            if (length >= sizeof(uint8_t)) {
                *(uint8_t*)value = power_module.monitoring_enabled;
                return true;
            }
            break;
        case 0x99: // enable_protection
            if (length >= sizeof(uint8_t)) {
                *(uint8_t*)value = power_module.protection_enabled;
                return true;
            }
            break;
        default:
            MODULE_LOG_WARN(&power_log_obj, "未知的参数ID: 0x%02X", param_id);
            return false;
    }
    
    return false;
}

/*---End of File----------------------------------------------------*/
