/**
  ******************************************************************************
  * @file:    
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "com.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef OP_READ
#define OP_READ 0x01
#endif
#ifndef OP_WRITE
#define OP_WRITE 0x02
#endif

// 设备控制任务属性
osThreadId_t com_taskHandle;
const osThreadAttr_t com_task_attributes = {
    .name = "com_task",
    .priority = (osPriority_t) osPriorityNormal5,
    .stack_size = 256 * 8
};

// UART 命令结构
typedef struct {
    uint8_t param_id;    // 参数编号
    uint8_t param_type;  // 参数类型
    char param_value[MAX_PARAM_VALUE_LEN]; // 参数值
} DeviceCommand;

// 全局变量
static st_uart_dma uart_dma_obj;
static st_uart_protocol uart_protocol_obj;
static QueueHandle_t command_queue;
static st_soft_time status_check_timer;

// 参数管理器
static ParamManager param_manager;
#define MAX_PARAMS 96
static ParamInfo param_list[MAX_PARAMS];

// 外部声明的数据变量（在lib_uart_protocol.c中定义）
extern int lib_uart_protocol_data1;
extern float lib_uart_protocol_data2;

// 外部声明的日志等级变量（在各模块中定义）
extern uint8_t maintain_log_level;
extern uint8_t manual_log_level;
extern uint8_t protector_log_level;
extern uint8_t motor_log_level;
extern uint8_t power_log_level;

// Motor模块参数变量（需要在com模块中注册）
extern uint32_t pwm_frequency;
extern uint32_t dead_time;
extern uint32_t soft_start_time;
extern uint8_t emergency_stop_trigger;

// Power模块参数变量（需要在com模块中注册）
extern float power_input_voltage_high_threshold;
extern float power_input_voltage_low_threshold;
extern float power_input_current_high_threshold;
extern float power_output_voltage_high_threshold;
extern float power_output_voltage_low_threshold;
extern float power_output_current_high_threshold;
extern float power_temperature_high_threshold;
extern float power_efficiency_min_threshold;
extern uint8_t power_monitoring_enabled;
extern uint8_t power_protection_enabled;

/**
 * @brief 初始化参数管理器
 * @details 将所有可访问的参数注册到参数管理器中
 * 
 * @return void
 */
void com_param_manager_init(void) {
    param_manager.param_list = param_list;
    param_manager.max_params = MAX_PARAMS;
    param_manager.param_count = 0;
    
    // 使用自增索引变量，避免硬编码
    uint8_t param_index = 0;
    
    /* --------------------------- [索引0-4]   --------------------------- */ 

    // 注册参数 lib_uart_protocol_data1 (整型，可读可写)
    param_list[param_index].param_id = 0x01;
    param_list[param_index].param_type = PARAM_TYPE_INT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(int);
    param_list[param_index].param_ptr = &lib_uart_protocol_data1;
    param_list[param_index].param_name = "data1";
    param_list[param_index].param_desc = "Integer data parameter 1";
    param_manager.param_count++;
    param_index++;
    
    // 注册参数 lib_uart_protocol_data2 (浮点型，可读可写)
    param_list[param_index].param_id = 0x02;
    param_list[param_index].param_type = PARAM_TYPE_FLOAT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(float);
    param_list[param_index].param_ptr = &lib_uart_protocol_data2;
    param_list[param_index].param_name = "data2";
    param_list[param_index].param_desc = "Float data parameter 2";
    param_manager.param_count++;
    param_index++;
    
    // 添加只读参数 - 系统版本号
    static uint16_t system_version = 0x0102; // 版本1.02
    param_list[param_index].param_id = 0x03;
    param_list[param_index].param_type = PARAM_TYPE_UINT16;
    param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
    param_list[param_index].max_length = sizeof(uint16_t);
    param_list[param_index].param_ptr = &system_version;
    param_list[param_index].param_name = "version";
    param_list[param_index].param_desc = "System version (read-only)";
    param_manager.param_count++;
    param_index++;
    
    // 添加布尔型参数 - 系统状态
    static bool system_status = true;
    param_list[param_index].param_id = 0x04;
    param_list[param_index].param_type = PARAM_TYPE_BOOL;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(bool);
    param_list[param_index].param_ptr = &system_status;
    param_list[param_index].param_name = "status";
    param_list[param_index].param_desc = "System running status";
    param_manager.param_count++;
    param_index++;
    
    // 添加字符串参数 - 设备名称
    static char device_name[16] = "STM32G474";
    param_list[param_index].param_id = 0x05;
    param_list[param_index].param_type = PARAM_TYPE_STRING;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(device_name);
    param_list[param_index].param_ptr = device_name;
    param_list[param_index].param_name = "name";
    param_list[param_index].param_desc = "Device name";
    param_manager.param_count++;
    param_index++;
    
    /* --------------------------- [索引5-9]   --------------------------- */ 
    
    // 添加各模块的日志等级参数
    // Maintain模块日志等级
    param_list[param_index].param_id = 0x06;
    param_list[param_index].param_type = PARAM_TYPE_LOG_LEVEL;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &maintain_log_level;
    param_list[param_index].param_name = "maintain_log_level";
    param_list[param_index].param_desc = "Maintain module log level (0-4)";
    param_list[param_index].write_callback = NULL;  // 不能设为NULL，这条语句执行前已经进行绑定，后期不会再绑定
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // Manual模块日志等级
    param_list[param_index].param_id = 0x07;
    param_list[param_index].param_type = PARAM_TYPE_LOG_LEVEL;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &manual_log_level;
    param_list[param_index].param_name = "manual_log_level";
    param_list[param_index].param_desc = "Manual module log level (0-4)";
    param_list[param_index].write_callback = NULL;  // 暂时设为NULL，后续由manual模块设置
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // Protector模块日志等级
    param_list[param_index].param_id = 0x08;
    param_list[param_index].param_type = PARAM_TYPE_LOG_LEVEL;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &protector_log_level;
    param_list[param_index].param_name = "protector_log_level";
    param_list[param_index].param_desc = "Protector module log level (0-4)";
    param_list[param_index].write_callback = NULL;  // 暂时设为NULL，后续由protector模块设置
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // Motor模块日志等级
    param_list[param_index].param_id = 0x09;
    param_list[param_index].param_type = PARAM_TYPE_LOG_LEVEL;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &motor_log_level;
    param_list[param_index].param_name = "motor_log_level";
    param_list[param_index].param_desc = "Motor module log level (0-4)";
    param_list[param_index].write_callback = NULL;  // 暂时设为NULL，后续由motor模块设置
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // Motor模块参数注册 (0x20-0x2C)
    // 电机0启动/停止
    static uint8_t motor0_start_stop_temp = 0;
    param_list[param_index].param_id = 0x20;
    param_list[param_index].param_type = PARAM_TYPE_UINT8;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &motor0_start_stop_temp;
    param_list[param_index].param_name = "motor0_start_stop";
    param_list[param_index].param_desc = "Motor0 Start/Stop (0:Stop, 1:Start)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    /* --------------------------- [索引10-14]   --------------------------- */ 

    // 电机1启动/停止
    static uint8_t motor1_start_stop_temp = 0;
    param_list[param_index].param_id = 0x21;
    param_list[param_index].param_type = PARAM_TYPE_UINT8;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &motor1_start_stop_temp;
    param_list[param_index].param_name = "motor1_start_stop";
    param_list[param_index].param_desc = "Motor1 Start/Stop (0:Stop, 1:Start)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 电机0方向
    static uint8_t motor0_direction_temp = 0;
    param_list[param_index].param_id = 0x22;
    param_list[param_index].param_type = PARAM_TYPE_UINT8;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &motor0_direction_temp;
    param_list[param_index].param_name = "motor0_direction";
    param_list[param_index].param_desc = "Motor0 Direction (0:Stop, 1:Forward, 2:Backward)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 电机1方向
    static uint8_t motor1_direction_temp = 0;
    param_list[param_index].param_id = 0x23;
    param_list[param_index].param_type = PARAM_TYPE_UINT8;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &motor1_direction_temp;
    param_list[param_index].param_name = "motor1_direction";
    param_list[param_index].param_desc = "Motor1 Direction (0:Stop, 1:Forward, 2:Backward)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 电机0速度
    static int32_t motor0_speed_temp = 0;
    param_list[param_index].param_id = 0x24;
    param_list[param_index].param_type = PARAM_TYPE_INT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(int32_t);
    param_list[param_index].param_ptr = &motor0_speed_temp;
    param_list[param_index].param_name = "motor0_speed";
    param_list[param_index].param_desc = "Motor0 Speed (RPM, -3000 to 3000)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 电机1速度
    static int32_t motor1_speed_temp = 0;
    param_list[param_index].param_id = 0x25;
    param_list[param_index].param_type = PARAM_TYPE_INT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(int32_t);
    param_list[param_index].param_ptr = &motor1_speed_temp;
    param_list[param_index].param_name = "motor1_speed";
    param_list[param_index].param_desc = "Motor1 Speed (RPM, -3000 to 3000)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    /* --------------------------- [索引15-19]   --------------------------- */ 

    // PWM频率
    param_list[param_index].param_id = 0x26;
    param_list[param_index].param_type = PARAM_TYPE_UINT32;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint32_t);
    param_list[param_index].param_ptr = &pwm_frequency;
    param_list[param_index].param_name = "pwm_frequency";
    param_list[param_index].param_desc = "PWM Frequency (Hz, 100-10000)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // PWM占空比
    static uint32_t pwm_duty_cycle_temp = 0;
    param_list[param_index].param_id = 0x27;
    param_list[param_index].param_type = PARAM_TYPE_UINT32;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint32_t);
    param_list[param_index].param_ptr = &pwm_duty_cycle_temp;
    param_list[param_index].param_name = "pwm_duty_cycle";
    param_list[param_index].param_desc = "PWM Duty Cycle (%, 0-100)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 死区时间
    param_list[param_index].param_id = 0x28;
    param_list[param_index].param_type = PARAM_TYPE_UINT32;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint32_t);
    param_list[param_index].param_ptr = &dead_time;
    param_list[param_index].param_name = "dead_time";
    param_list[param_index].param_desc = "Dead Time (µs, 0-1000)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 软启动时间
    param_list[param_index].param_id = 0x29;
    param_list[param_index].param_type = PARAM_TYPE_UINT32;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint32_t);
    param_list[param_index].param_ptr = &soft_start_time;
    param_list[param_index].param_name = "soft_start_time";
    param_list[param_index].param_desc = "Soft Start Time (ms, 100-10000)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 紧急停止（特殊处理，写入时触发紧急停止）
    extern uint8_t emergency_stop_trigger;
    param_list[param_index].param_id = 0x2A;
    param_list[param_index].param_type = PARAM_TYPE_UINT8;
    param_list[param_index].permission = PARAM_PERMISSION_WRITE_ONLY;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &emergency_stop_trigger;
    param_list[param_index].param_name = "emergency_stop";
    param_list[param_index].param_desc = "Emergency Stop (1:Trigger emergency stop)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    /* --------------------------- [索引20-24]   --------------------------- */ 

    // 电机0状态（只读，需要特殊处理）
    static uint32_t motor0_status_temp = 0;
    param_list[param_index].param_id = 0x2B;
    param_list[param_index].param_type = PARAM_TYPE_UINT32;
    param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
    param_list[param_index].max_length = sizeof(uint32_t);
    param_list[param_index].param_ptr = &motor0_status_temp;
    param_list[param_index].param_name = "motor0_status";
    param_list[param_index].param_desc = "Motor0 Status (running+direction+speed+error_count)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 电机1状态（只读，需要特殊处理）
    static uint32_t motor1_status_temp = 0;
    param_list[param_index].param_id = 0x2C;
    param_list[param_index].param_type = PARAM_TYPE_UINT32;
    param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
    param_list[param_index].max_length = sizeof(uint32_t);
    param_list[param_index].param_ptr = &motor1_status_temp;
    param_list[param_index].param_name = "motor1_status";
    param_list[param_index].param_desc = "Motor1 Status (running+direction+speed+error_count)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 电机0占空比（可读可写）
    static uint32_t motor0_duty_cycle_temp = 10;
    param_list[param_index].param_id = 0x2D;
    param_list[param_index].param_type = PARAM_TYPE_UINT32;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint32_t);
    param_list[param_index].param_ptr = &motor0_duty_cycle_temp;
    param_list[param_index].param_name = "motor0_duty_cycle";
    param_list[param_index].param_desc = "Motor0 Duty Cycle (%, 0-100)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 电机1占空比（可读可写）
    static uint32_t motor1_duty_cycle_temp = 10;
    param_list[param_index].param_id = 0x2E;
    param_list[param_index].param_type = PARAM_TYPE_UINT32;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint32_t);
    param_list[param_index].param_ptr = &motor1_duty_cycle_temp;
    param_list[param_index].param_name = "motor1_duty_cycle";
    param_list[param_index].param_desc = "Motor1 Duty Cycle (%, 0-100)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    
    // Power模块日志等级
    param_list[param_index].param_id = 0x30;
    param_list[param_index].param_type = PARAM_TYPE_LOG_LEVEL;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &power_log_level;
    param_list[param_index].param_name = "power_log_level";
    param_list[param_index].param_desc = "Power module log level (0-4)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;

    /* --------------------------- [索引25-29]   --------------------------- */ 

    // Power模块参数注册 (0x90-0xA4)
    // 输入电压上限阈值
    param_list[param_index].param_id = 0x90;
    param_list[param_index].param_type = PARAM_TYPE_FLOAT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(float);
    param_list[param_index].param_ptr = &power_input_voltage_high_threshold;
    param_list[param_index].param_name = "input_voltage_high_threshold";
    param_list[param_index].param_desc = "Input voltage high threshold (V)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 输入电压下限阈值
    param_list[param_index].param_id = 0x91;
    param_list[param_index].param_type = PARAM_TYPE_FLOAT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(float);
    param_list[param_index].param_ptr = &power_input_voltage_low_threshold;
    param_list[param_index].param_name = "input_voltage_low_threshold";
    param_list[param_index].param_desc = "Input voltage low threshold (V)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 输入电流上限阈值
    param_list[param_index].param_id = 0x92;
    param_list[param_index].param_type = PARAM_TYPE_FLOAT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(float);
    param_list[param_index].param_ptr = &power_input_current_high_threshold;
    param_list[param_index].param_name = "input_current_high_threshold";
    param_list[param_index].param_desc = "Input current high threshold (A)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 输出电压上限阈值
    param_list[param_index].param_id = 0x93;
    param_list[param_index].param_type = PARAM_TYPE_FLOAT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(float);
    param_list[param_index].param_ptr = &power_output_voltage_high_threshold;
    param_list[param_index].param_name = "output_voltage_high_threshold";
    param_list[param_index].param_desc = "Output voltage high threshold (V)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 输出电压下限阈值
    param_list[param_index].param_id = 0x94;
    param_list[param_index].param_type = PARAM_TYPE_FLOAT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(float);
    param_list[param_index].param_ptr = &power_output_voltage_low_threshold;
    param_list[param_index].param_name = "output_voltage_low_threshold";
    param_list[param_index].param_desc = "Output voltage low threshold (V)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    /* --------------------------- [索引30-34]   --------------------------- */ 

    // 输出电流上限阈值
    param_list[param_index].param_id = 0x95;
    param_list[param_index].param_type = PARAM_TYPE_FLOAT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(float);
    param_list[param_index].param_ptr = &power_output_current_high_threshold;
    param_list[param_index].param_name = "output_current_high_threshold";
    param_list[param_index].param_desc = "Output current high threshold (A)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 温度上限阈值
    param_list[param_index].param_id = 0x96;
    param_list[param_index].param_type = PARAM_TYPE_FLOAT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(float);
    param_list[param_index].param_ptr = &power_temperature_high_threshold;
    param_list[param_index].param_name = "temperature_high_threshold";
    param_list[param_index].param_desc = "Temperature high threshold (°C)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 效率下限阈值
    param_list[param_index].param_id = 0x97;
    param_list[param_index].param_type = PARAM_TYPE_FLOAT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(float);
    param_list[param_index].param_ptr = &power_efficiency_min_threshold;
    param_list[param_index].param_name = "efficiency_min_threshold";
    param_list[param_index].param_desc = "Efficiency minimum threshold (%)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 启用监控
    param_list[param_index].param_id = 0x98;
    param_list[param_index].param_type = PARAM_TYPE_UINT8;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &power_monitoring_enabled;
    param_list[param_index].param_name = "enable_monitoring";
    param_list[param_index].param_desc = "Enable monitoring (0:Disable, 1:Enable)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // 启用保护
    param_list[param_index].param_id = 0x99;
    param_list[param_index].param_type = PARAM_TYPE_UINT8;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &power_protection_enabled;
    param_list[param_index].param_name = "enable_protection";
    param_list[param_index].param_desc = "Enable protection (0:Disable, 1:Enable)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    /* --------------------------- [索引35-39]   --------------------------- */ 

    // Encoder模块日志等级
    extern uint8_t encoder_log_level;
    param_list[param_index].param_id = 0x33;
    param_list[param_index].param_type = PARAM_TYPE_LOG_LEVEL;
    param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &encoder_log_level;
    param_list[param_index].param_name = "encoder_log_level";
    param_list[param_index].param_desc = "Encoder module log level (0-4)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // Encoder模块参数注册 (0x40-0x4C)
    // X轴编码器位置（只读）
    static int32_t encoder_x_position_temp = 0;
    param_list[param_index].param_id = 0x40;
    param_list[param_index].param_type = PARAM_TYPE_INT;
    param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
    param_list[param_index].max_length = sizeof(int32_t);
    param_list[param_index].param_ptr = &encoder_x_position_temp;
    param_list[param_index].param_name = "encoder_x_position";
    param_list[param_index].param_desc = "X-axis encoder position (pulses)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
    // X轴编码器状态（只读）
    static uint8_t encoder_x_status_temp = 0;
    param_list[param_index].param_id = 0x42;
    param_list[param_index].param_type = PARAM_TYPE_UINT8;
    param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
    param_list[param_index].max_length = sizeof(uint8_t);
    param_list[param_index].param_ptr = &encoder_x_status_temp;
    param_list[param_index].param_name = "encoder_x_status";
    param_list[param_index].param_desc = "X-axis encoder status (0:stopped, 1:running)";
    param_list[param_index].write_callback = NULL;
    param_list[param_index].read_callback = NULL;
    param_list[param_index].callback_user_data = NULL;
    param_manager.param_count++;
    param_index++;
    
     
     // BLDC模块日志等级
     extern uint8_t bldc_log_level;
     param_list[param_index].param_id = 0x50;
     param_list[param_index].param_type = PARAM_TYPE_LOG_LEVEL;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(uint8_t);
     param_list[param_index].param_ptr = &bldc_log_level;
     param_list[param_index].param_name = "bldc_log_level";
     param_list[param_index].param_desc = "BLDC module log level (0-4)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // BLDC模块参数注册 (0x60-0x9F, 6个电机 × 6个参数)
     // 电机0参数 (0x60-0x65)
     static uint32_t bldc_motor0_speed_temp = 0;
     param_list[param_index].param_id = 0x60;
     param_list[param_index].param_type = PARAM_TYPE_UINT32;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(uint32_t);
     param_list[param_index].param_ptr = &bldc_motor0_speed_temp;
     param_list[param_index].param_name = "bldc_motor0_speed";
     param_list[param_index].param_desc = "BLDC Motor0 Speed (RPM)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
    /* --------------------------- [索引40-44]   --------------------------- */ 
     static uint32_t bldc_motor0_frequency_temp = 0;
     param_list[param_index].param_id = 0x61;
     param_list[param_index].param_type = PARAM_TYPE_UINT32;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(uint32_t);
     param_list[param_index].param_ptr = &bldc_motor0_frequency_temp;
     param_list[param_index].param_name = "bldc_motor0_frequency";
     param_list[param_index].param_desc = "BLDC Motor0 Frequency (Hz)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     static uint32_t bldc_motor0_duty_cycle_temp = 0;
     param_list[param_index].param_id = 0x62;
     param_list[param_index].param_type = PARAM_TYPE_UINT32;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(uint32_t);
     param_list[param_index].param_ptr = &bldc_motor0_duty_cycle_temp;
     param_list[param_index].param_name = "bldc_motor0_duty_cycle";
     param_list[param_index].param_desc = "BLDC Motor0 Duty Cycle (%)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     static uint32_t bldc_motor0_dead_time_temp = 0;
     param_list[param_index].param_id = 0x63;
     param_list[param_index].param_type = PARAM_TYPE_UINT32;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(uint32_t);
     param_list[param_index].param_ptr = &bldc_motor0_dead_time_temp;
     param_list[param_index].param_name = "bldc_motor0_dead_time";
     param_list[param_index].param_desc = "BLDC Motor0 Dead Time (ns)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     static uint8_t bldc_motor0_direction_temp = 0;
     param_list[param_index].param_id = 0x64;
     param_list[param_index].param_type = PARAM_TYPE_UINT8;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(uint8_t);
     param_list[param_index].param_ptr = &bldc_motor0_direction_temp;
     param_list[param_index].param_name = "bldc_motor0_direction";
     param_list[param_index].param_desc = "BLDC Motor0 Direction (0:Forward, 1:Reverse)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     static uint8_t bldc_motor0_status_temp = 0;
     param_list[param_index].param_id = 0x65;
     param_list[param_index].param_type = PARAM_TYPE_UINT8;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(uint8_t);
     param_list[param_index].param_ptr = &bldc_motor0_status_temp;
     param_list[param_index].param_name = "bldc_motor0_status";
     param_list[param_index].param_desc = "BLDC Motor0 Status (0:Stopped, 1:Running, 2:Fault)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
    /* --------------------------- [索引45-49]   --------------------------- */ 
     // BMS模块日志等级
     extern uint8_t bms_log_level;
     param_list[param_index].param_id = 0x70;
     param_list[param_index].param_type = PARAM_TYPE_LOG_LEVEL;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(uint8_t);
     param_list[param_index].param_ptr = &bms_log_level;
     param_list[param_index].param_name = "bms_log_level";
     param_list[param_index].param_desc = "BMS module log level (0-4)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // BMS模块参数注册 (0x71-0x85)
     // 启用监控
     static uint8_t bms_enable_monitoring_temp = 1;
     param_list[param_index].param_id = 0x71;
     param_list[param_index].param_type = PARAM_TYPE_BOOL;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(bool);
     param_list[param_index].param_ptr = &bms_enable_monitoring_temp;
     param_list[param_index].param_name = "enable_monitoring";
     param_list[param_index].param_desc = "Enable BMS monitoring (0:disabled, 1:enabled)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 电压上限阈值
     static float bms_voltage_high_threshold_temp = 54.0f;
     param_list[param_index].param_id = 0x72;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_voltage_high_threshold_temp;
     param_list[param_index].param_name = "voltage_high_threshold";
     param_list[param_index].param_desc = "Voltage high threshold (V)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 电压下限阈值
     static float bms_voltage_low_threshold_temp = 42.0f;
     param_list[param_index].param_id = 0x73;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_voltage_low_threshold_temp;
     param_list[param_index].param_name = "voltage_low_threshold";
     param_list[param_index].param_desc = "Voltage low threshold (V)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 充电电流阈值
     static float bms_current_charge_threshold_temp = 10.0f;
     param_list[param_index].param_id = 0x74;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_current_charge_threshold_temp;
     param_list[param_index].param_name = "current_charge_threshold";
     param_list[param_index].param_desc = "Current charge threshold (A)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
    /* --------------------------- [索引50-54]   --------------------------- */
     // 放电电流阈值
     static float bms_current_discharge_threshold_temp = 20.0f;
     param_list[param_index].param_id = 0x75;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_current_discharge_threshold_temp;
     param_list[param_index].param_name = "current_discharge_threshold";
     param_list[param_index].param_desc = "Current discharge threshold (A)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 温度上限阈值
     static float bms_temperature_high_threshold_temp = 60.0f;
     param_list[param_index].param_id = 0x76;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_temperature_high_threshold_temp;
     param_list[param_index].param_name = "temperature_high_threshold";
     param_list[param_index].param_desc = "Temperature high threshold (°C)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 温度下限阈值
     static float bms_temperature_low_threshold_temp = -20.0f;
     param_list[param_index].param_id = 0x77;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_temperature_low_threshold_temp;
     param_list[param_index].param_name = "temperature_low_threshold";
     param_list[param_index].param_desc = "Temperature low threshold (°C)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 启用保护
     static uint8_t bms_enable_protection_temp = 1;
     param_list[param_index].param_id = 0x78;
     param_list[param_index].param_type = PARAM_TYPE_BOOL;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(bool);
     param_list[param_index].param_ptr = &bms_enable_protection_temp;
     param_list[param_index].param_name = "enable_protection";
     param_list[param_index].param_desc = "Enable BMS protection (0:disabled, 1:enabled)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 电压校准因子
     static float bms_voltage_calibration_factor_temp = 1.0f;
     param_list[param_index].param_id = 0x79;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_voltage_calibration_factor_temp;
     param_list[param_index].param_name = "voltage_calibration_factor";
     param_list[param_index].param_desc = "Voltage calibration factor";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
    /* --------------------------- [索引55-59]   --------------------------- */
     // 电流校准因子
     static float bms_current_calibration_factor_temp = 1.0f;
     param_list[param_index].param_id = 0x7A;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_current_calibration_factor_temp;
     param_list[param_index].param_name = "current_calibration_factor";
     param_list[param_index].param_desc = "Current calibration factor";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 电压偏移
     static float bms_voltage_offset_temp = 0.0f;
     param_list[param_index].param_id = 0x7B;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_voltage_offset_temp;
     param_list[param_index].param_name = "voltage_offset";
     param_list[param_index].param_desc = "Voltage offset (V)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 电流偏移
     static float bms_current_offset_temp = 0.0f;
     param_list[param_index].param_id = 0x7C;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_WRITE;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_current_offset_temp;
     param_list[param_index].param_name = "current_offset";
     param_list[param_index].param_desc = "Current offset (A)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 总电压 (只读)
     static float bms_total_voltage_temp = 0.0f;
     param_list[param_index].param_id = 0x7D;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_total_voltage_temp;
     param_list[param_index].param_name = "total_voltage";
     param_list[param_index].param_desc = "Total voltage (V, read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 电流 (只读)
     static float bms_current_temp = 0.0f;
     param_list[param_index].param_id = 0x7E;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_current_temp;
     param_list[param_index].param_name = "current";
     param_list[param_index].param_desc = "Current (A, read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
    /* --------------------------- [索引60-64]   --------------------------- */

     // 温度 (只读)
     static float bms_temperature_temp = 0.0f;
     param_list[param_index].param_id = 0x7F;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_temperature_temp;
     param_list[param_index].param_name = "temperature";
     param_list[param_index].param_desc = "Temperature (°C, read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 荷电状态 (只读)
     static float bms_soc_temp = 0.0f;
     param_list[param_index].param_id = 0x80;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_soc_temp;
     param_list[param_index].param_name = "soc";
     param_list[param_index].param_desc = "State of charge (%, read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 健康状态 (只读)
     static float bms_soh_temp = 0.0f;
     param_list[param_index].param_id = 0x81;
     param_list[param_index].param_type = PARAM_TYPE_FLOAT;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(float);
     param_list[param_index].param_ptr = &bms_soh_temp;
     param_list[param_index].param_name = "soh";
     param_list[param_index].param_desc = "State of health (%, read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // BMS状态 (只读)
     static uint8_t bms_state_temp = 0;
     param_list[param_index].param_id = 0x82;
     param_list[param_index].param_type = PARAM_TYPE_UINT8;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(uint8_t);
     param_list[param_index].param_ptr = &bms_state_temp;
     param_list[param_index].param_name = "state";
     param_list[param_index].param_desc = "BMS state (read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 保护标志位 (只读)
     static uint32_t bms_protection_flags_temp = 0;
     param_list[param_index].param_id = 0x83;
     param_list[param_index].param_type = PARAM_TYPE_UINT32;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(uint32_t);
     param_list[param_index].param_ptr = &bms_protection_flags_temp;
     param_list[param_index].param_name = "protection_flags";
     param_list[param_index].param_desc = "Protection flags (read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     /* --------------------------- [索引65-69]  --------------------------- */

     // 电池单体数量 (只读)
     static uint8_t bms_cell_count_temp = 1;
     param_list[param_index].param_id = 0x84;
     param_list[param_index].param_type = PARAM_TYPE_UINT8;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(uint8_t);
     param_list[param_index].param_ptr = &bms_cell_count_temp;
     param_list[param_index].param_name = "cell_count";
     param_list[param_index].param_desc = "Battery cell count (read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 循环次数 (只读)
     static uint32_t bms_cycle_count_temp = 0;
     param_list[param_index].param_id = 0x85;
     param_list[param_index].param_type = PARAM_TYPE_UINT32;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(uint32_t);
     param_list[param_index].param_ptr = &bms_cycle_count_temp;
     param_list[param_index].param_name = "cycle_count";
     param_list[param_index].param_desc = "Cycle count (read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // 运行时间 (只读)
     static uint32_t bms_runtime_hours_temp = 0;
     param_list[param_index].param_id = 0x86;
     param_list[param_index].param_type = PARAM_TYPE_UINT32;
     param_list[param_index].permission = PARAM_PERMISSION_READ_ONLY;
     param_list[param_index].max_length = sizeof(uint32_t);
     param_list[param_index].param_ptr = &bms_runtime_hours_temp;
     param_list[param_index].param_name = "runtime_hours";
     param_list[param_index].param_desc = "Runtime hours (read-only)";
     param_list[param_index].write_callback = NULL;
     param_list[param_index].read_callback = NULL;
     param_list[param_index].callback_user_data = NULL;
     param_manager.param_count++;
     param_index++;
     
     // [索引70-74] 预留参数空间
     // [索引75-79] 预留参数空间
     // [索引80-84] 预留参数空间
     // [索引85-89] 预留参数空间
     // [索引90-94] 预留参数空间
     // 在此处继续添加更多参数...
 }

/**
 * @brief 根据参数ID获取参数信息
 * @param param_id 参数ID
 * @return ParamInfo* 参数信息指针，如果未找到返回NULL
 */
ParamInfo* com_param_manager_get_param(uint8_t param_id) {
    for (uint8_t i = 0; i < param_manager.param_count; i++) {
        if (param_manager.param_list[i].param_id == param_id) {
            return &param_manager.param_list[i];
        }
    }
    return NULL;
}

/**
 * @brief 根据参数名称获取参数信息
 * @param param_name 参数名称
 * @return ParamInfo* 参数信息指针，如果未找到返回NULL
 */
ParamInfo* com_param_manager_get_param_by_name(const char* param_name) {
    if (!param_name) {
        return NULL;
    }
    
    for (uint8_t i = 0; i < param_manager.param_count; i++) {
        if (strcmp(param_manager.param_list[i].param_name, param_name) == 0) {
            return &param_manager.param_list[i];
        }
    }
    return NULL;
}

/**
 * @brief 读取参数值
 * @param param_id 参数ID
 * @param value 输出缓冲区
 * @param length 输出长度
 * @return bool 是否成功
 */
bool com_param_manager_read_param(uint8_t param_id, void* value, uint8_t* length) {
    ParamInfo* param = com_param_manager_get_param(param_id);
    if (!param || !value || !length) {
        return false;
    }
    
    // 检查读权限
    if ((param->permission != PARAM_PERMISSION_READ_ONLY) && 
        (param->permission != PARAM_PERMISSION_READ_WRITE)) {
        return false;
    }
    
    // 如果有读回调函数，先调用回调函数更新参数值
    if (param->read_callback != NULL) {
        param->read_callback(param_id, value, length, param->callback_user_data);
        return true; // 读回调函数已经处理了数据，直接返回
    }
    
    // 根据参数类型读取数据
    switch (param->param_type) {
        case PARAM_TYPE_INT:
            *((int*)value) = *((int*)param->param_ptr);
            *length = sizeof(int);
            break;
        case PARAM_TYPE_FLOAT:
            *((float*)value) = *((float*)param->param_ptr);
            *length = sizeof(float);
            break;
        case PARAM_TYPE_BOOL:
            *((bool*)value) = *((bool*)param->param_ptr);
            *length = sizeof(bool);
            break;
        case PARAM_TYPE_UINT8:
            *((uint8_t*)value) = *((uint8_t*)param->param_ptr);
            *length = sizeof(uint8_t);
            break;
        case PARAM_TYPE_UINT16:
            *((uint16_t*)value) = *((uint16_t*)param->param_ptr);
            *length = sizeof(uint16_t);
            break;
        case PARAM_TYPE_UINT32:
            *((uint32_t*)value) = *((uint32_t*)param->param_ptr);
            *length = sizeof(uint32_t);
            break;
        case PARAM_TYPE_STRING:
            strncpy((char*)value, (char*)param->param_ptr, param->max_length);
            *length = strlen((char*)param->param_ptr);
            break;
        case PARAM_TYPE_LOG_LEVEL:
            *((uint8_t*)value) = *((uint8_t*)param->param_ptr);
            *length = sizeof(uint8_t);
            break;
        default:
            return false;
    }
    
    return true;
}

/**
 * @brief 写入参数值
 * @param param_id 参数ID
 * @param value 输入值
 * @param length 输入长度
 * @return bool 是否成功
 */
bool com_param_manager_write_param(uint8_t param_id, const void* value, uint8_t length) {
    ParamInfo* param = com_param_manager_get_param(param_id);
    if (!param || !value) {
        return false;
    }
    
    // 检查写权限
    if ((param->permission != PARAM_PERMISSION_WRITE_ONLY) && 
        (param->permission != PARAM_PERMISSION_READ_WRITE)) {
        return false;
    }
    
    bool write_success = false;
    
    // 根据参数类型写入数据
    switch (param->param_type) {
        case PARAM_TYPE_INT:
            if (length == sizeof(int)) {
                *((int*)param->param_ptr) = *((int*)value);
                write_success = true;
            }
            break;
        case PARAM_TYPE_FLOAT:
            if (length == sizeof(float)) {
                *((float*)param->param_ptr) = *((float*)value);
                write_success = true;
            }
            break;
        case PARAM_TYPE_BOOL:
            if (length == sizeof(bool)) {
                *((bool*)param->param_ptr) = *((bool*)value);
                write_success = true;
            }
            break;
        case PARAM_TYPE_UINT8:
            if (length == sizeof(uint8_t)) {
                *((uint8_t*)param->param_ptr) = *((uint8_t*)value);
                write_success = true;
            }
            break;
        case PARAM_TYPE_UINT16:
            if (length == sizeof(uint16_t)) {
                *((uint16_t*)param->param_ptr) = *((uint16_t*)value);
                write_success = true;
            }
            break;
        case PARAM_TYPE_UINT32:
            if (length == sizeof(uint32_t)) {
                *((uint32_t*)param->param_ptr) = *((uint32_t*)value);
                write_success = true;
            }
            break;
        case PARAM_TYPE_STRING:
            if (length <= param->max_length) {
                strncpy((char*)param->param_ptr, (char*)value, length);
                ((char*)param->param_ptr)[length] = '\0';
                write_success = true;
            }
            break;
        case PARAM_TYPE_LOG_LEVEL:
            if (length == sizeof(uint8_t)) {
                uint8_t log_level = *((uint8_t*)value);
                // 验证日志等级范围 (0-4)
                if (log_level <= LOG_LEVEL_DEBUG) {
                    *((uint8_t*)param->param_ptr) = log_level;
                    write_success = true;
                }
            }
            break;
        default:
            break;
    }
    
    // 如果写入成功且有回调函数，则调用回调函数
    if (write_success && param->write_callback != NULL) {
        param->write_callback(param_id, value, length, param->callback_user_data);
    }
    
    // 特殊处理：紧急停止参数
    if (write_success && param_id == 0x2A) {
        uint8_t trigger_value = *((uint8_t*)value);
        if (trigger_value == 1) {
            // 调用motor模块的紧急停止函数
            extern void motor_emergency_stop(void);
            motor_emergency_stop();
        }
    }
    
    return write_success;
}

/**
 * @brief 获取参数管理器中的参数总数
 * @return uint8_t 参数总数
 */
uint8_t com_param_manager_get_param_count(void) {
    return param_manager.param_count;
}

/**
 * @brief 获取参数管理器中的参数列表
 * @return ParamInfo* 参数列表指针
 */
ParamInfo* com_param_manager_get_param_list(void) {
    return param_manager.param_list;
}

/**
 * @brief 设置参数的写回调函数
 * @param param_id 参数ID
 * @param callback 回调函数指针
 * @param user_data 用户数据指针
 * @return bool 设置成功返回true，失败返回false
 */
bool com_param_manager_set_write_callback(uint8_t param_id, ParamWriteCallback callback, void* user_data) {
    ParamInfo* param = com_param_manager_get_param(param_id);
    if (!param) {
        return false;
    }
    
    param->write_callback = callback;
    param->callback_user_data = user_data;
    return true;
}

/**
 * @brief 设置参数的读回调函数
 * @param param_id 参数ID
 * @param callback 回调函数指针
 * @param user_data 用户数据指针
 * @return bool 设置成功返回true，失败返回false
 */
bool com_param_manager_set_read_callback(uint8_t param_id, ParamReadCallback callback, void* user_data) {
    ParamInfo* param = com_param_manager_get_param(param_id);
    if (!param) {
        return false;
    }
    
    param->read_callback = callback;
    param->callback_user_data = user_data;
    return true;
}

/**
 * @brief UART协议回调函数
 * @details 处理UART协议层的接收数据，解析命令并执行相应操作
 *          支持读写操作：OP_READ(0x01)用于读取参数值，OP_WRITE(0x02)用于设置参数值
 * 
 * @param ptr 指向UART协议实例的指针 (st_uart_protocol_ptr)
 * @param error 错误代码，UART_PROTOCOL_ERROR_NONE表示无错误
 * @param data 接收到的数据指针 (当前未使用)
 * @param len 数据长度 (当前未使用)
 * @param arg 用户自定义参数指针 (当前未使用)
 * 
 * @note 该函数在UART协议层接收到完整帧时被调用
 * @note 对于写操作(OP_WRITE)：解析参数ID、类型和值，将命令加入队列等待处理
 * @note 对于读操作(OP_READ)：根据参数ID返回对应的参数值，并发送响应帧
 * 
 * @return void
 */
static void com_uart_protocol_callback(void* ptr, 
                                       int error, 
                                       uint8_t* data, 
                                       uint32_t len, 
                                       void* arg) {
    st_uart_protocol_ptr protocol = (st_uart_protocol_ptr)ptr;

    // 有错误直接返回
    if (error != UART_PROTOCOL_ERROR_NONE) {
        return;
    }
    
    // 直接解析param_buffer和rx_buffer
    if (protocol->rx_buffer[2] == OP_WRITE) {
        DeviceCommand cmd;
        cmd.param_id = protocol->rx_buffer[4];
        cmd.param_type = protocol->rx_buffer[5];
        if (protocol->rx_buffer[6] < MAX_PARAM_VALUE_LEN) {
            strncpy(cmd.param_value, (char*)protocol->param_buffer, protocol->rx_buffer[6]);
            cmd.param_value[protocol->rx_buffer[6]] = '\0';
        } else {
            cmd.param_value[0] = '\0';
        }
        xQueueSend(command_queue, &cmd, portMAX_DELAY);

        // 发送写操作响应帧
        uint8_t response_data[32];
        uint8_t response_len = 0;
        
        // 验证参数ID和类型
        ParamInfo* param = com_param_manager_get_param(cmd.param_id);
        if (param && param->param_type == cmd.param_type) {
            // 参数有效，返回成功响应
            response_len = sprintf((char*)response_data, "OK");
        } else {
            // 参数无效，返回错误响应
            response_len = sprintf((char*)response_data, "ERROR");
        }
        
        // 发送写操作响应帧
        lib_uart_protocol_send_frame(&uart_protocol_obj, OP_WRITE, cmd.param_id, cmd.param_type, response_data, response_len);

    } else if (protocol->rx_buffer[2] == OP_READ) {
        // 处理读请求并发送响应
        uint8_t param_id = protocol->rx_buffer[4];
        uint8_t response_data[32] = {0};
        uint8_t response_len = 0;
        
        ParamInfo* param = com_param_manager_get_param(param_id);
        if (param) {
            // 参数存在，读取值
            void* value_ptr = response_data;
            uint8_t value_len = 0;
            
            if (com_param_manager_read_param(param_id, value_ptr, &value_len)) {
                // 根据参数类型格式化响应数据
                switch (param->param_type) {
                    case PARAM_TYPE_INT:
                        response_len = sprintf((char*)response_data, "%d", *((int*)value_ptr));
                        break;
                    case PARAM_TYPE_FLOAT:
                        response_len = sprintf((char*)response_data, "%.2f", *((float*)value_ptr));
                        break;
                    case PARAM_TYPE_BOOL:
                        response_len = sprintf((char*)response_data, "%s", *((bool*)value_ptr) ? "true" : "false");
                        break;
                    case PARAM_TYPE_UINT8:
                        response_len = sprintf((char*)response_data, "%u", *((uint8_t*)value_ptr));
                        break;
                    case PARAM_TYPE_UINT16:
                        response_len = sprintf((char*)response_data, "%u", *((uint16_t*)value_ptr));
                        break;
                    case PARAM_TYPE_UINT32:
                        response_len = sprintf((char*)response_data, "%lu", *((uint32_t*)value_ptr));
                        break;
                    case PARAM_TYPE_STRING:
                        strcpy((char*)response_data, (char*)value_ptr);
                        response_len = strlen((char*)response_data);
                        break;
                    default:
                        response_len = sprintf((char*)response_data, "UNKNOWN_TYPE");
                        break;
                }
            } else {
                response_len = sprintf((char*)response_data, "READ_ERROR");
            }
        } else {
            // 无效参数ID
            response_len = sprintf((char*)response_data, "INVALID_ID");
        }
        
        // 发送响应帧
        lib_uart_protocol_send_frame(&uart_protocol_obj, OP_READ, param_id, param ? param->param_type : PARAM_TYPE_INT, response_data, response_len);
    }
}

// 定时器回调：周期性检查设备状态
__attribute__((unused)) static void status_check_callback(void* arg) {
    // 可扩展：检查设备状态，触发事件或日志
}

/**
 * @brief 通信任务主函数
 * @details 通信任务的核心处理函数，负责处理UART协议通信和命令队列
 *          该函数运行在独立的FreeRTOS任务中，优先级为osPriorityNormal5
 * 
 * @param argument 任务参数指针 (当前未使用，为NULL)
 * 
 * @note 该函数为无限循环，包含以下主要功能：
 *       1. 调用 lib_uart_protocol_process 处理UART协议队列
 *       2. 从命令队列中接收并处理写入命令
 *       3. 根据参数类型和ID更新对应的全局变量
 *       4. 每10ms执行一次循环，降低CPU使用率
 * 
 * @return void
 */
void com_task_func(void *argument) {
    DeviceCommand cmd;
    for (;;) {
        // 处理 UART 协议队列
        lib_uart_protocol_process(&uart_protocol_obj);

        // 处理写入命令
        if (xQueueReceive(command_queue, &cmd, 0) == pdTRUE) {
            // 使用参数管理器写入参数
            ParamInfo* param = com_param_manager_get_param(cmd.param_id);
            if (param) {
                // 根据参数类型转换字符串值
                switch (param->param_type) {
                    case PARAM_TYPE_INT: {
                        int value = atoi(cmd.param_value);
                        com_param_manager_write_param(cmd.param_id, &value, sizeof(int));
                        break;
                    }
                    case PARAM_TYPE_FLOAT: {
                        float value = atof(cmd.param_value);
                        com_param_manager_write_param(cmd.param_id, &value, sizeof(float));
                        break;
                    }
                    case PARAM_TYPE_BOOL: {
                        bool value = (strcmp(cmd.param_value, "true") == 0 || 
                                    strcmp(cmd.param_value, "1") == 0);
                        com_param_manager_write_param(cmd.param_id, &value, sizeof(bool));
                        break;
                    }
                    case PARAM_TYPE_UINT8: {
                        uint8_t value = (uint8_t)atoi(cmd.param_value);
                        com_param_manager_write_param(cmd.param_id, &value, sizeof(uint8_t));
                        break;
                    }
                    case PARAM_TYPE_UINT16: {
                        uint16_t value = (uint16_t)atoi(cmd.param_value);
                        com_param_manager_write_param(cmd.param_id, &value, sizeof(uint16_t));
                        break;
                    }
                    case PARAM_TYPE_UINT32: {
                        uint32_t value = (uint32_t)atol(cmd.param_value);
                        com_param_manager_write_param(cmd.param_id, &value, sizeof(uint32_t));
                        break;
                    }
                    case PARAM_TYPE_STRING: {
                        com_param_manager_write_param(cmd.param_id, cmd.param_value, strlen(cmd.param_value));
                        break;
                    }
                    default:
                        break;
                }
            }
        }

        osDelay(10); // 10ms 延迟，降低 CPU 使用率
    }
}

/**
 * @brief 初始化通信任务和UART协议
 * @details 完成通信系统的完整初始化，包括UART硬件驱动、协议层配置和任务创建
 *          使用适配器模式连接硬件驱动层和协议层，实现解耦设计
 * 
 * @note 初始化流程：
 *       1. 初始化参数管理器
 *       2. 创建UART DMA实例 (USART1, Uart0)
 *       3. 配置协议层结构体的硬件相关函数指针
 *       4. 配置协议层结构体的定时器相关函数指针
 *       5. 配置协议层结构体的协议接口函数指针
 *       6. 调用协议层配置和初始化函数
 *       7. 创建命令队列 (容量10个DeviceCommand)
 *       8. 创建通信任务 (com_task_func)
 * 
 * @note 硬件配置：
 *       - UART实例: USART1, Uart0
 *       - 波特率: UART_DMA_DEFAULT_BAUDRATE
 *       - 校验位: UART_PROTOCOL_PARITY_NONE
 *       - 回调函数: com_uart_protocol_callback
 * 
 * @note 任务配置：
 *       - 任务名称: "com_task"
 *       - 优先级: osPriorityNormal5
 *       - 栈大小: 256 * 8 bytes
 * 
 * @return void
 */
void com_task_init(void) {
    // 初始化参数管理器
    com_param_manager_init();
    
    // 初始化 UART DMA 实例
    drv_uart_dma_create(&uart_dma_obj, USART1, Uart0);

    // 直接赋值协议层结构体的所有硬件相关函数指针
    uart_protocol_obj.uart_dma_ptr = &uart_dma_obj;
    uart_protocol_obj.send = drv_uart_send_impl;
    uart_protocol_obj.receive = drv_uart_receive_impl;
    uart_protocol_obj.set_baudrate = drv_uart_set_baudrate_impl;
    uart_protocol_obj.set_parity = drv_uart_set_parity_impl;
    uart_protocol_obj.enable_interrupts = drv_uart_enable_interrupts_impl;
    uart_protocol_obj.get_id = drv_uart_get_id_impl;
    uart_protocol_obj.get_hw_ptr = drv_uart_get_hw_ptr_impl;
    uart_protocol_obj.get_rx_buffer = drv_uart_get_rx_buffer_impl;
    uart_protocol_obj.register_tx_complete_callback = drv_uart_register_tx_complete_callback_impl;
    uart_protocol_obj.register_rx_complete_callback = drv_uart_register_rx_complete_callback_impl;
    uart_protocol_obj.register_idle_callback = drv_uart_register_idle_callback_impl;
    uart_protocol_obj.register_error_callback = drv_uart_register_error_callback_impl;

    // 定时器相关赋值
    uart_protocol_obj.timeout_timer = &status_check_timer;
    uart_protocol_obj.timer_set_argument = (TimerSetArgumentFunc)status_check_timer.setr_argument;
    uart_protocol_obj.timer_start = (TimerStartFunc)status_check_timer.start;
    uart_protocol_obj.timer_stop = (TimerStopFunc)status_check_timer.stop;
    uart_protocol_obj.timer_set_callback = (TimerSetCallbackFunc)status_check_timer.setr_call_back;

    // 协议层接口函数指针赋值
    uart_protocol_obj.configure = lib_uart_protocol_configure;
    uart_protocol_obj.initialize = lib_uart_protocol_initialize;
    uart_protocol_obj.process = lib_uart_protocol_process;
    uart_protocol_obj.send_frame = lib_uart_protocol_send_frame;
    uart_protocol_obj.receive_frame = lib_uart_protocol_receive_frame;

    // 配置和初始化协议层
    uart_protocol_obj.configure(&uart_protocol_obj);
    uart_protocol_obj.initialize(&uart_protocol_obj,
                                 UART_DMA_DEFAULT_BAUDRATE,
                                 UART_PROTOCOL_PARITY_NONE,
                                 com_uart_protocol_callback,
                                 NULL);

    // 创建命令队列
    command_queue = xQueueCreate(10, sizeof(DeviceCommand));
    
    // 创建设备控制任务
    com_taskHandle = osThreadNew(com_task_func, NULL, &com_task_attributes);
}

/*---End of File----------------------------------------------------*/
