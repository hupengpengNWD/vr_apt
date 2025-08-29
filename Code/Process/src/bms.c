/**
  ******************************************************************************
  * @file:    bms.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "bms.h"
#include "drv_adc_tim_dma.h"
#include "drv_timer_countdown.h"
#include "lib_adc_tim_dma.h"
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
#include <math.h>

// 前向声明
static bool bms_create_adc_instance(void);
static void bms_init_config(void);
static void bms_init_status(void);
static void bms_process_command(BmsCommand* cmd);
static void bms_update_measurements(void);
static void bms_estimate_soc(void);
static void bms_check_protection(void);
static void bms_trigger_protection(BmsProtectionType protection_type);
static void bms_set_threshold(uint8_t target_id, float value);
static void bms_adc_data_ready_callback(uint16_t* data, uint32_t length, void* user_data);
static void bms_adc_error_callback(uint32_t error_code, void* user_data);
static void bms_adc_create_wrapper(void* adc_ptr, uint8_t adc_id, void* timer, uint32_t trigger_freq_hz);
static void bms_sample_timer_callback(void* timer_ptr);
static void bms_protection_timer_callback(void* timer_ptr);

// BMS任务属性
osThreadId_t bms_taskHandle;
const osThreadAttr_t bms_task_attributes = {
    .name = "bms_task",
    .priority = (osPriority_t) osPriorityNormal4,
    .stack_size = 256 * 4
};

// BMS监控任务属性
osThreadId_t bms_monitor_taskHandle;
const osThreadAttr_t bms_monitor_task_attributes = {
    .name = "bms_monitor_task",
    .priority = (osPriority_t) osPriorityNormal3,
    .stack_size = 256 * 2
};

// BMS模块日志实例
static st_uart_log bms_log_obj;

// 日志等级变量（供com模块访问）
uint8_t bms_log_level = LOG_LEVEL_NONE;

// 日志等级变化标志
static bool bms_log_level_changing = false;

/* BMS模块调试参数变量 */
float voltage_high_threshold = 54.0f;      // 电压上限阈值 (V) - 12S锂电池
float voltage_low_threshold = 42.0f;       // 电压下限阈值 (V)
float current_charge_threshold = 10.0f;    // 充电电流上限 (A)
float current_discharge_threshold = 20.0f; // 放电电流上限 (A)
float temperature_high_threshold = 60.0f;  // 温度上限阈值 (°C)
uint8_t enable_monitoring = 1;             // 启用监控
uint8_t enable_protection = 1;             // 启用保护

// 全局变量
static st_adc_tim_dma_lib adc_lib = {0};   // ADC库实例
static QueueHandle_t bms_command_queue;     // BMS命令队列
static SemaphoreHandle_t bms_status_sem;    // BMS状态信号量
static st_soft_time bms_sample_timer;       // BMS采样定时器
static st_soft_time bms_protection_timer;   // BMS保护检查定时器

// BMS状态和配置
static BmsStatus bms_status = {0};
static BmsConfig bms_config = {0};


static float voltage_raw = 0.0f;            // 原始电压值
static float current_raw = 0.0f;            // 原始电流值

// ADC校准参数
static float voltage_calibration_factor = 1.0f;  // 电压校准因子
static float current_calibration_factor = 1.0f;  // 电流校准因子
static float voltage_offset = 0.0f;              // 电压偏移
static float current_offset = 0.0f;              // 电流偏移

// 保护状态
static uint32_t protection_flags = 0;
static uint32_t protection_delay_counters[6] = {0}; // 保护延时计数器

// 包装函数，用于类型转换
static void bms_adc_create_wrapper(void* adc_ptr, uint8_t adc_id, void* timer, uint32_t trigger_freq_hz) {
    drv_adc_tim_dma_create_impl(adc_ptr, (et_AdcTimDma_id)adc_id, (TIM_TypeDef*)timer, trigger_freq_hz);
}

// 电池均衡状态
static bool cell_balancing_active = false;
static uint8_t balancing_cells[BMS_MAX_CELL_COUNT] = {0};

/**
 * @brief 初始化BMS任务
 */
void bms_task_init(void) {
    // 初始化日志
    lib_uart_log_init(&bms_log_obj, "BMS", LOG_LEVEL_INFO);
    bms_log_level = LOG_LEVEL_INFO;
    
    // 创建命令队列
    bms_command_queue = xQueueCreate(10, sizeof(BmsCommand));
    if (!bms_command_queue) {
        MODULE_LOG_ERROR(&bms_log_obj, "Failed to create BMS command queue");
        return;
    }
    
    // 创建状态信号量
    bms_status_sem = xSemaphoreCreateBinary();
    if (!bms_status_sem) {
        MODULE_LOG_ERROR(&bms_log_obj, "Failed to create BMS status semaphore");
        return;
    }
    
    // ADC硬件已经在main函数中通过drv_adc_dma_hw_init初始化
    // 这里只需要创建ADC实例
    if (!bms_create_adc_instance()) {
        MODULE_LOG_ERROR(&bms_log_obj, "Failed to create ADC instance");
        return;
    }
    
    // 初始化BMS配置
    bms_init_config();
    
    // 初始化BMS状态
    bms_init_status();
    
    // 创建BMS任务
    bms_taskHandle = osThreadNew(bms_task_func, NULL, &bms_task_attributes);
    if (bms_taskHandle == NULL) {
        MODULE_LOG_ERROR(&bms_log_obj, "Failed to create BMS task");
        return;
    }
    
    // 创建BMS监控任务
    bms_monitor_taskHandle = osThreadNew(bms_monitor_task_func, NULL, &bms_monitor_task_attributes);
    if (bms_monitor_taskHandle == NULL) {
        MODULE_LOG_ERROR(&bms_log_obj, "Failed to create BMS monitor task");
        return;
    }
    
    // 初始化采样定时器
    bms_sample_timer.SoftTime_id = SoftTime2;
    drv_timer_countdown_create(&bms_sample_timer);
    bms_sample_timer.setr_argument(&bms_sample_timer, PeriodicMode, 100); // 100ms周期，与硬件定时器频率匹配
    bms_sample_timer.setr_call_back(&bms_sample_timer, bms_sample_timer_callback, NULL);
    bms_sample_timer.start(&bms_sample_timer);
    
    // 初始化保护检查定时器
    bms_protection_timer.SoftTime_id = SoftTime3;
    drv_timer_countdown_create(&bms_protection_timer);
    bms_protection_timer.setr_argument(&bms_protection_timer, PeriodicMode, BMS_PROTECTION_CHECK_INTERVAL_MS);
    bms_protection_timer.setr_call_back(&bms_protection_timer, bms_protection_timer_callback, NULL);
    bms_protection_timer.start(&bms_protection_timer);
    
    // 注册参数读写回调函数到com模块
    com_param_manager_set_read_callback(BMS_PARAM_ENABLE_MONITORING, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_VOLTAGE_HIGH_THRESHOLD, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_VOLTAGE_LOW_THRESHOLD, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_CURRENT_CHARGE_THRESHOLD, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_CURRENT_DISCHARGE_THRESHOLD, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_TEMPERATURE_HIGH_THRESHOLD, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_TEMPERATURE_LOW_THRESHOLD, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_ENABLE_PROTECTION, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_VOLTAGE_CALIBRATION_FACTOR, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_CURRENT_CALIBRATION_FACTOR, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_VOLTAGE_OFFSET, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_CURRENT_OFFSET, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_TOTAL_VOLTAGE, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_CURRENT, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_TEMPERATURE, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_SOC, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_SOH, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_STATE, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_PROTECTION_FLAGS, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_CELL_COUNT, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_CYCLE_COUNT, bms_param_read_callback, NULL);
    com_param_manager_set_read_callback(BMS_PARAM_RUNTIME_HOURS, bms_param_read_callback, NULL);
    
    com_param_manager_set_write_callback(BMS_PARAM_ENABLE_MONITORING, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_VOLTAGE_HIGH_THRESHOLD, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_VOLTAGE_LOW_THRESHOLD, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_CURRENT_CHARGE_THRESHOLD, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_CURRENT_DISCHARGE_THRESHOLD, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_TEMPERATURE_HIGH_THRESHOLD, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_TEMPERATURE_LOW_THRESHOLD, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_ENABLE_PROTECTION, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_VOLTAGE_CALIBRATION_FACTOR, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_CURRENT_CALIBRATION_FACTOR, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_VOLTAGE_OFFSET, bms_param_write_callback, NULL);
    com_param_manager_set_write_callback(BMS_PARAM_CURRENT_OFFSET, bms_param_write_callback, NULL);
    
    MODULE_LOG_INFO(&bms_log_obj, "BMS task initialized successfully");
}

/**
 * @brief 创建ADC实例
 */
static bool bms_create_adc_instance(void) {
    // 初始化库层实例
    st_adc_tim_dma_lib_ptr lib_ptr = &adc_lib;
    if (!lib_adc_tim_dma_init(&lib_ptr, BMS_ADC_ID, BMS_SAMPLE_FREQ_HZ, BMS_CHANNEL_MASK)) {
        MODULE_LOG_ERROR(&bms_log_obj, "BMS模块ADC库实例初始化失败");
        return false;
    }
    
    // 设置驱动层函数指针
    if (!lib_adc_tim_dma_set_driver_functions(
        &adc_lib,
        bms_adc_create_wrapper,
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
        MODULE_LOG_ERROR(&bms_log_obj, "BMS模块驱动层函数指针设置失败");
        return false;
    }
    
    // 注册回调函数
    lib_adc_tim_dma_register_data_ready_callback(&adc_lib, bms_adc_data_ready_callback, NULL);
    lib_adc_tim_dma_register_error_callback(&adc_lib, bms_adc_error_callback, NULL);
    
    // 启动采样
    if (!lib_adc_tim_dma_start_sampling(&adc_lib)) {
        MODULE_LOG_ERROR(&bms_log_obj, "BMS模块ADC采样启动失败");
        return false;
    }
    
    MODULE_LOG_INFO(&bms_log_obj, "BMS模块ADC实例创建成功");
    return true;
}

/**
 * @brief 初始化BMS配置
 */
static void bms_init_config(void) {
    bms_config.voltage_high_threshold = voltage_high_threshold;
    bms_config.voltage_low_threshold = voltage_low_threshold;
    bms_config.current_charge_threshold = current_charge_threshold;
    bms_config.current_discharge_threshold = current_discharge_threshold;
    bms_config.temperature_high_threshold = temperature_high_threshold;
    bms_config.temperature_low_threshold = -20.0f;
    bms_config.protection_delay_ms = 1000;
    bms_config.enable_auto_shutdown = true;
    bms_config.enable_cell_balancing = false;
}

/**
 * @brief 初始化BMS状态
 */
static void bms_init_status(void) {
    memset(&bms_status, 0, sizeof(bms_status));
    bms_status.state = BMS_STATE_NORMAL;
    bms_status.cell_count = 1; // 默认单电池
    
    // 初始化电池单体
    for (int i = 0; i < BMS_MAX_CELL_COUNT; i++) {
        bms_status.cells[i].cell_id = i;
        bms_status.cells[i].is_healthy = true;
    }
}

/**
 * @brief BMS主任务函数
 */
void bms_task_func(void *argument) {
    BmsCommand cmd;
    
    MODULE_LOG_INFO(&bms_log_obj, "BMS task started");
    
    // ADC采样已经通过硬件定时器自动启动，无需手动启动
    
    for (;;) {
        // 处理命令队列
        if (xQueueReceive(bms_command_queue, &cmd, pdMS_TO_TICKS(10)) == pdTRUE) {
            bms_process_command(&cmd);
        }
        
        // 更新日志等级
        if (bms_log_level_changing) {
            lib_uart_log_set_level(&bms_log_obj, bms_log_level);
            bms_log_level_changing = false;
        }
        
        // 任务延时
        osDelay(10);
    }
}



/**
 * @brief BMS监控任务函数
 */
void bms_monitor_task_func(void *argument) {
    MODULE_LOG_INFO(&bms_log_obj, "BMS monitor task started");
    
    for (;;) {
        // 定时器回调函数会自动处理采样和保护检查，无需轮询
        // 任务延时
        osDelay(100); // 增加延时，因为不再需要频繁检查定时器
    }
}

/**
 * @brief 处理BMS命令
 */
static void bms_process_command(BmsCommand* cmd) {
    if (!cmd) return;
    
    switch (cmd->cmd_type) {
        case BMS_CMD_ENABLE_MONITORING:
            bms_enable_monitoring(cmd->enable);
            break;
        case BMS_CMD_DISABLE_MONITORING:
            bms_enable_monitoring(false);
            break;
        case BMS_CMD_SET_THRESHOLD:
            bms_set_threshold(cmd->target_id, cmd->value);
            break;
        case BMS_CMD_ENABLE_PROTECTION:
            bms_enable_protection(cmd->enable);
            break;
        case BMS_CMD_DISABLE_PROTECTION:
            bms_enable_protection(false);
            break;
        case BMS_CMD_RESET_PROTECTION:
            bms_reset_protection();
            break;
        case BMS_CMD_START_BALANCING:
            bms_start_cell_balancing();
            break;
        case BMS_CMD_STOP_BALANCING:
            bms_stop_cell_balancing();
            break;
        case BMS_CMD_CALIBRATE_ADC:
            bms_calibrate_adc();
            break;
        default:
            MODULE_LOG_WARN(&bms_log_obj, "Unknown BMS command: %d", cmd->cmd_type);
            break;
    }
}

/**
 * @brief 更新测量数据
 * @details 此函数由硬件定时器触发的ADC转换完成回调函数调用
 *          硬件定时器以100Hz频率持续触发ADC采样，DMA自动传输数据
 */
static void bms_update_measurements(void) {
    if (!enable_monitoring) {
        return;
    }
    
    // 检查是否有新数据（由硬件定时器触发的ADC转换产生）
    if (!lib_adc_tim_dma_has_new_data(&adc_lib)) {
        return;
    }
    
    // 获取ADC缓冲区（硬件定时器持续采样的数据）
    uint16_t data_buffer[4];
    uint32_t data_length = lib_adc_tim_dma_get_latest_data(&adc_lib, data_buffer, 4);
    if (data_length == 0) {
        return;
    }
    
    // 读取电压和电流值
    voltage_raw = (float)data_buffer[BMS_ADC_VOLTAGE_CHANNEL];
    current_raw = (float)data_buffer[BMS_ADC_CURRENT_CHANNEL];
    
    // 应用校准和转换
    float voltage = (voltage_raw * voltage_calibration_factor) + voltage_offset;
    float current = (current_raw * current_calibration_factor) + current_offset;
    
    // 转换为实际物理量
    voltage = voltage * 3.3f / 4096.0f * 20.0f; // 分压比为20:1
    current = (current - 2048.0f) * 3.3f / 4096.0f / 0.1f; // 电流传感器灵敏度为0.1V/A
    
    // 更新状态
    bms_status.total_voltage = voltage;
    bms_status.current = current;
    
    // 更新电池单体电压（简化处理，假设只有一个电池）
    if (bms_status.cell_count > 0) {
        bms_status.cells[0].voltage = voltage;
    }
    
    // 估算SOC（简化算法）
    if (BMS_ENABLE_SOC_ESTIMATION) {
        bms_estimate_soc();
    }
    
    // 更新运行时间
    bms_status.runtime_hours += 1; // 每100ms增加1小时（简化处理）
}

/**
 * @brief 估算SOC
 */
static void bms_estimate_soc(void) {
    // 简化的SOC估算算法
    float voltage_ratio = (bms_status.total_voltage - bms_config.voltage_low_threshold) / 
                          (bms_config.voltage_high_threshold - bms_config.voltage_low_threshold);
    
    bms_status.soc = voltage_ratio * 100.0f;
    if (bms_status.soc > 100.0f) bms_status.soc = 100.0f;
    if (bms_status.soc < 0.0f) bms_status.soc = 0.0f;
}

/**
 * @brief 检查保护条件
 */
static void bms_check_protection(void) {
    if (!enable_protection) {
        return;
    }
    
    uint32_t new_protection_flags = 0;
    
    // 过压保护
    if (bms_status.total_voltage > bms_config.voltage_high_threshold) {
        if (++protection_delay_counters[BMS_PROTECTION_OVERVOLTAGE] >= 
            (bms_config.protection_delay_ms / BMS_PROTECTION_CHECK_INTERVAL_MS)) {
            new_protection_flags |= (1 << BMS_PROTECTION_OVERVOLTAGE);
            bms_trigger_protection(BMS_PROTECTION_OVERVOLTAGE);
        }
    } else {
        protection_delay_counters[BMS_PROTECTION_OVERVOLTAGE] = 0;
    }
    
    // 欠压保护
    if (bms_status.total_voltage < bms_config.voltage_low_threshold) {
        if (++protection_delay_counters[BMS_PROTECTION_UNDERVOLTAGE] >= 
            (bms_config.protection_delay_ms / BMS_PROTECTION_CHECK_INTERVAL_MS)) {
            new_protection_flags |= (1 << BMS_PROTECTION_UNDERVOLTAGE);
            bms_trigger_protection(BMS_PROTECTION_UNDERVOLTAGE);
        }
    } else {
        protection_delay_counters[BMS_PROTECTION_UNDERVOLTAGE] = 0;
    }
    
    // 过流保护
    if (fabs(bms_status.current) > bms_config.current_discharge_threshold) {
        if (++protection_delay_counters[BMS_PROTECTION_OVERCURRENT] >= 
            (bms_config.protection_delay_ms / BMS_PROTECTION_CHECK_INTERVAL_MS)) {
            new_protection_flags |= (1 << BMS_PROTECTION_OVERCURRENT);
            bms_trigger_protection(BMS_PROTECTION_OVERCURRENT);
        }
    } else {
        protection_delay_counters[BMS_PROTECTION_OVERCURRENT] = 0;
    }
    
    // 更新保护标志
    bms_status.protection_flags = new_protection_flags;
    protection_flags = new_protection_flags;
    
    // 更新BMS状态
    if (new_protection_flags != 0) {
        bms_status.state = BMS_STATE_CRITICAL;
    } else {
        bms_status.state = BMS_STATE_NORMAL;
    }
}

/**
 * @brief 触发保护
 */
static void bms_trigger_protection(BmsProtectionType protection_type) {
    MODULE_LOG_WARN(&bms_log_obj, "BMS protection triggered: %s", 
                         bms_get_protection_string(protection_type));
    
    // 硬件定时器持续采样，无需手动停止
    
    // 停止电池均衡
    bms_stop_cell_balancing();
    
    // 这里可以添加更多的保护动作，如关闭负载、发送报警等
}



// 公共接口函数实现

bool bms_send_command(BmsCommand* cmd) {
    if (!cmd || !bms_command_queue) {
        return false;
    }
    
    return xQueueSend(bms_command_queue, cmd, pdMS_TO_TICKS(100)) == pdTRUE;
}

bool bms_enable_monitoring(bool enable) {
    enable_monitoring = enable ? 1 : 0;
    
    if (enable) {
        MODULE_LOG_INFO(&bms_log_obj, "BMS monitoring enabled");
        // 硬件定时器已经负责ADC采样，不需要手动启动
    } else {
        MODULE_LOG_INFO(&bms_log_obj, "BMS monitoring disabled");
        // 硬件定时器持续采样，但可以通过回调函数控制数据处理
    }
    
    return true;
}

bool bms_enable_protection(bool enable) {
    enable_protection = enable ? 1 : 0;
    
    if (enable) {
        MODULE_LOG_INFO(&bms_log_obj, "BMS protection enabled");
    } else {
        MODULE_LOG_INFO(&bms_log_obj, "BMS protection disabled");
    }
    
    return true;
}

bool bms_reset_protection(void) {
    protection_flags = 0;
    bms_status.protection_flags = 0;
    memset(protection_delay_counters, 0, sizeof(protection_delay_counters));
    bms_status.state = BMS_STATE_NORMAL;
    
    MODULE_LOG_INFO(&bms_log_obj, "BMS protection reset");
    return true;
}

bool bms_start_cell_balancing(void) {
    if (!bms_config.enable_cell_balancing) {
        return false;
    }
    
    cell_balancing_active = true;
    MODULE_LOG_INFO(&bms_log_obj, "Cell balancing started");
    return true;
}

bool bms_stop_cell_balancing(void) {
    cell_balancing_active = false;
    memset(balancing_cells, 0, sizeof(balancing_cells));
    MODULE_LOG_INFO(&bms_log_obj, "Cell balancing stopped");
    return true;
}

bool bms_calibrate_adc(void) {
    // 简化的ADC校准
    voltage_offset = -voltage_raw;
    current_offset = -current_raw + 2048.0f;
    
    MODULE_LOG_INFO(&bms_log_obj, "ADC calibration completed");
    return true;
}

BmsStatus* bms_get_status(void) {
    return &bms_status;
}

BmsConfig* bms_get_config(void) {
    return &bms_config;
}

bool bms_set_config(BmsConfig* config) {
    if (!config) {
        return false;
    }
    
    memcpy(&bms_config, config, sizeof(BmsConfig));
    return true;
}

bool bms_is_monitoring_enabled(void) {
    return enable_monitoring != 0;
}

bool bms_is_protection_enabled(void) {
    return enable_protection != 0;
}

bool bms_is_cell_balancing_active(void) {
    return cell_balancing_active;
}

float bms_get_total_voltage(void) {
    return bms_status.total_voltage;
}

float bms_get_current(void) {
    return bms_status.current;
}

float bms_get_temperature(void) {
    return bms_status.temperature;
}

float bms_get_soc(void) {
    return bms_status.soc;
}

float bms_get_soh(void) {
    return bms_status.soh;
}

uint32_t bms_get_cycle_count(void) {
    return bms_status.cycle_count;
}

uint32_t bms_get_runtime_hours(void) {
    return bms_status.runtime_hours;
}

uint8_t bms_get_cell_count(void) {
    return bms_status.cell_count;
}

BatteryCell* bms_get_cell_info(uint8_t cell_id) {
    if (cell_id >= BMS_MAX_CELL_COUNT) {
        return NULL;
    }
    return &bms_status.cells[cell_id];
}

uint32_t bms_get_protection_flags(void) {
    return protection_flags;
}

bool bms_is_protection_triggered(BmsProtectionType protection_type) {
    if (protection_type >= 6) {
        return false;
    }
    return (protection_flags & (1 << protection_type)) != 0;
}

const char* bms_get_protection_string(BmsProtectionType protection_type) {
    switch (protection_type) {
        case BMS_PROTECTION_OVERVOLTAGE: return "Overvoltage";
        case BMS_PROTECTION_UNDERVOLTAGE: return "Undervoltage";
        case BMS_PROTECTION_OVERCURRENT: return "Overcurrent";
        case BMS_PROTECTION_OVERTEMPERATURE: return "Overtemperature";
        case BMS_PROTECTION_SHORT_CIRCUIT: return "Short Circuit";
        default: return "Unknown";
    }
}

// 辅助函数声明
static bool bms_create_adc_instance(void);
static void bms_init_config(void);
static void bms_init_status(void);
static void bms_process_command(BmsCommand* cmd);
static void bms_update_measurements(void);
static void bms_estimate_soc(void);
static void bms_check_protection(void);
static void bms_trigger_protection(BmsProtectionType protection_type);

static void bms_set_threshold(uint8_t target_id, float value);

/**
 * @brief 设置阈值
 */
static void bms_set_threshold(uint8_t target_id, float value) {
    switch (target_id) {
        case 0: // 电压上限
            bms_config.voltage_high_threshold = value;
            voltage_high_threshold = value;
            break;
        case 1: // 电压下限
            bms_config.voltage_low_threshold = value;
            voltage_low_threshold = value;
            break;
        case 2: // 电流上限
            bms_config.current_discharge_threshold = value;
            current_discharge_threshold = value;
            break;
        case 3: // 温度上限
            bms_config.temperature_high_threshold = value;
            temperature_high_threshold = value;
            break;
        default:
            MODULE_LOG_WARN(&bms_log_obj, "Unknown threshold target: %d", target_id);
            break;
    }
}

// BMS模块参数回调函数实现

void bms_param_write_callback(uint8_t param_id, const void* value, uint8_t length, void* user_data) {
    if (!value || length == 0) return;
    
    switch (param_id) {
        case BMS_PARAM_ENABLE_MONITORING:
            if (length == 1) {
                uint8_t enable = *(uint8_t*)value;
                bms_enable_monitoring(enable != 0);
                MODULE_LOG_INFO(&bms_log_obj, "BMS monitoring: %s", enable ? "enabled" : "disabled");
            }
            break;
        case BMS_PARAM_VOLTAGE_HIGH_THRESHOLD:
            if (length == 4) {
                float threshold = *(float*)value;
                voltage_high_threshold = threshold;
                bms_config.voltage_high_threshold = threshold;
                MODULE_LOG_INFO(&bms_log_obj, "Voltage high threshold: %.2f V", threshold);
            }
            break;
        case BMS_PARAM_VOLTAGE_LOW_THRESHOLD:
            if (length == 4) {
                float threshold = *(float*)value;
                voltage_low_threshold = threshold;
                bms_config.voltage_low_threshold = threshold;
                MODULE_LOG_INFO(&bms_log_obj, "Voltage low threshold: %.2f V", threshold);
            }
            break;
        case BMS_PARAM_CURRENT_CHARGE_THRESHOLD:
            if (length == 4) {
                float threshold = *(float*)value;
                current_charge_threshold = threshold;
                bms_config.current_charge_threshold = threshold;
                MODULE_LOG_INFO(&bms_log_obj, "Current charge threshold: %.2f A", threshold);
            }
            break;
        case BMS_PARAM_CURRENT_DISCHARGE_THRESHOLD:
            if (length == 4) {
                float threshold = *(float*)value;
                current_discharge_threshold = threshold;
                bms_config.current_discharge_threshold = threshold;
                MODULE_LOG_INFO(&bms_log_obj, "Current discharge threshold: %.2f A", threshold);
            }
            break;
        case BMS_PARAM_TEMPERATURE_HIGH_THRESHOLD:
            if (length == 4) {
                float threshold = *(float*)value;
                temperature_high_threshold = threshold;
                bms_config.temperature_high_threshold = threshold;
                MODULE_LOG_INFO(&bms_log_obj, "Temperature high threshold: %.1f °C", threshold);
            }
            break;
        case BMS_PARAM_TEMPERATURE_LOW_THRESHOLD:
            if (length == 4) {
                float threshold = *(float*)value;
                bms_config.temperature_low_threshold = threshold;
                MODULE_LOG_INFO(&bms_log_obj, "Temperature low threshold: %.1f °C", threshold);
            }
            break;
        case BMS_PARAM_ENABLE_PROTECTION:
            if (length == 1) {
                uint8_t enable = *(uint8_t*)value;
                bms_enable_protection(enable != 0);
                MODULE_LOG_INFO(&bms_log_obj, "BMS protection: %s", enable ? "enabled" : "disabled");
            }
            break;
        case BMS_PARAM_VOLTAGE_CALIBRATION_FACTOR:
            if (length == 4) {
                float factor = *(float*)value;
                voltage_calibration_factor = factor;
                MODULE_LOG_INFO(&bms_log_obj, "Voltage calibration factor: %.4f", factor);
            }
            break;
        case BMS_PARAM_CURRENT_CALIBRATION_FACTOR:
            if (length == 4) {
                float factor = *(float*)value;
                current_calibration_factor = factor;
                MODULE_LOG_INFO(&bms_log_obj, "Current calibration factor: %.4f", factor);
            }
            break;
        case BMS_PARAM_VOLTAGE_OFFSET:
            if (length == 4) {
                float offset = *(float*)value;
                voltage_offset = offset;
                MODULE_LOG_INFO(&bms_log_obj, "Voltage offset: %.4f V", offset);
            }
            break;
        case BMS_PARAM_CURRENT_OFFSET:
            if (length == 4) {
                float offset = *(float*)value;
                current_offset = offset;
                MODULE_LOG_INFO(&bms_log_obj, "Current offset: %.4f A", offset);
            }
            break;
        default:
            MODULE_LOG_WARN(&bms_log_obj, "Unknown write parameter ID: 0x%02X", param_id);
            break;
    }
}

void bms_param_read_callback(uint8_t param_id, void* value, uint8_t* length, void* user_data) {
    if (!value || !length) return;
    
    switch (param_id) {
        case BMS_PARAM_ENABLE_MONITORING:
            if (*length >= 1) {
                *(uint8_t*)value = enable_monitoring;
                *length = 1;
            }
            break;
        case BMS_PARAM_VOLTAGE_HIGH_THRESHOLD:
            if (*length >= 4) {
                *(float*)value = voltage_high_threshold;
                *length = 4;
            }
            break;
        case BMS_PARAM_VOLTAGE_LOW_THRESHOLD:
            if (*length >= 4) {
                *(float*)value = voltage_low_threshold;
                *length = 4;
            }
            break;
        case BMS_PARAM_CURRENT_CHARGE_THRESHOLD:
            if (*length >= 4) {
                *(float*)value = current_charge_threshold;
                *length = 4;
            }
            break;
        case BMS_PARAM_CURRENT_DISCHARGE_THRESHOLD:
            if (*length >= 4) {
                *(float*)value = current_discharge_threshold;
                *length = 4;
            }
            break;
        case BMS_PARAM_TEMPERATURE_HIGH_THRESHOLD:
            if (*length >= 4) {
                *(float*)value = temperature_high_threshold;
                *length = 4;
            }
            break;
        case BMS_PARAM_TEMPERATURE_LOW_THRESHOLD:
            if (*length >= 4) {
                *(float*)value = bms_config.temperature_low_threshold;
                *length = 4;
            }
            break;
        case BMS_PARAM_ENABLE_PROTECTION:
            if (*length >= 1) {
                *(uint8_t*)value = enable_protection;
                *length = 1;
            }
            break;
        case BMS_PARAM_VOLTAGE_CALIBRATION_FACTOR:
            if (*length >= 4) {
                *(float*)value = voltage_calibration_factor;
                *length = 4;
            }
            break;
        case BMS_PARAM_CURRENT_CALIBRATION_FACTOR:
            if (*length >= 4) {
                *(float*)value = current_calibration_factor;
                *length = 4;
            }
            break;
        case BMS_PARAM_VOLTAGE_OFFSET:
            if (*length >= 4) {
                *(float*)value = voltage_offset;
                *length = 4;
            }
            break;
        case BMS_PARAM_CURRENT_OFFSET:
            if (*length >= 4) {
                *(float*)value = current_offset;
                *length = 4;
            }
            break;
        case BMS_PARAM_TOTAL_VOLTAGE:
            if (*length >= 4) {
                *(float*)value = bms_status.total_voltage;
                *length = 4;
            }
            break;
        case BMS_PARAM_CURRENT:
            if (*length >= 4) {
                *(float*)value = bms_status.current;
                *length = 4;
            }
            break;
        case BMS_PARAM_TEMPERATURE:
            if (*length >= 4) {
                *(float*)value = bms_status.temperature;
                *length = 4;
            }
            break;
        case BMS_PARAM_SOC:
            if (*length >= 4) {
                *(float*)value = bms_status.soc;
                *length = 4;
            }
            break;
        case BMS_PARAM_SOH:
            if (*length >= 4) {
                *(float*)value = bms_status.soh;
                *length = 4;
            }
            break;
        case BMS_PARAM_STATE:
            if (*length >= 1) {
                *(uint8_t*)value = (uint8_t)bms_status.state;
                *length = 1;
            }
            break;
        case BMS_PARAM_PROTECTION_FLAGS:
            if (*length >= 4) {
                *(uint32_t*)value = protection_flags;
                *length = 4;
            }
            break;
        case BMS_PARAM_CELL_COUNT:
            if (*length >= 1) {
                *(uint8_t*)value = bms_status.cell_count;
                *length = 1;
            }
            break;
        case BMS_PARAM_CYCLE_COUNT:
            if (*length >= 4) {
                *(uint32_t*)value = bms_status.cycle_count;
                *length = 4;
            }
            break;
        case BMS_PARAM_RUNTIME_HOURS:
            if (*length >= 4) {
                *(uint32_t*)value = bms_status.runtime_hours;
                *length = 4;
            }
            break;
        default:
            MODULE_LOG_WARN(&bms_log_obj, "Unknown read parameter ID: 0x%02X", param_id);
            break;
    }
}

/**
 * @brief ADC数据就绪回调函数
 * @param data ADC数据指针
 * @param length 数据长度
 * @param user_data 用户数据指针
 */
static void bms_adc_data_ready_callback(uint16_t* data, uint32_t length, void* user_data) {
    // 更新测量值
    bms_update_measurements();
}

/**
 * @brief ADC错误回调函数
 * @param error_code 错误代码
 * @param user_data 用户数据指针
 */
static void bms_adc_error_callback(uint32_t error_code, void* user_data) {
    MODULE_LOG_ERROR(&bms_log_obj, "ADC错误: %lu", error_code);
}

/**
 * @brief 采样定时器回调函数
 * @param timer_ptr 定时器指针
 */
static void bms_sample_timer_callback(void* timer_ptr) {
    // 硬件定时器已经负责ADC采样，这里只做状态更新
    if (enable_monitoring) {
        // 可以在这里做其他周期性工作，如状态统计、数据记录等
        // 不需要手动启动ADC采样，硬件定时器会自动触发
    }
}

/**
 * @brief 保护检查定时器回调函数
 * @param timer_ptr 定时器指针
 */
static void bms_protection_timer_callback(void* timer_ptr) {
    // 检查保护条件
    if (enable_protection) {
        bms_check_protection();
    }
}

/*---End of File----------------------------------------------------*/
