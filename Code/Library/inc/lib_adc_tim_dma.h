/**
  ******************************************************************************
  * @file:    lib_adc_tim_dma.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#ifndef LIB_ADC_TIM_DMA_H
#define LIB_ADC_TIM_DMA_H

#include <stdint.h>
#include <stdbool.h>

// 前向声明，避免直接依赖驱动层
// typedef struct st_adc_tim_dma* st_adc_tim_dma_ptr;  // 前向声明，不包含具体定义


#ifdef __cplusplus
extern "C" {
#endif

/* 宏定义 */
#define ADC_TIM_DMA_LIB_MAX_INSTANCES     3   // 最大实例数量
#define ADC_TIM_DMA_LIB_BUFFER_SIZE       64  // 库级缓冲区大小

/* 前向声明 - 避免直接依赖驱动层 */
// typedef struct st_adc_tim_dma* st_adc_tim_dma_ptr;  // 前向声明，不包含具体定义

/* 回调函数类型定义 */
typedef void (*AdcTimDmaDataReadyCallback)(uint16_t* data, uint32_t length, void* user_data);
typedef void (*AdcTimDmaErrorCallback)(uint32_t error_code, void* user_data);

/* 硬件操作函数指针类型 - 使用void*参数实现解耦 */
typedef void (*AdcTimDmaCreateFunc)(void* adc_ptr, uint8_t adc_id, void* timer, uint32_t trigger_freq_hz);
typedef void (*AdcTimDmaInitFunc)(void* adc_ptr, uint32_t resolution, uint32_t sample_time);
typedef void (*AdcTimDmaEnableChannelFunc)(void* adc_ptr, uint8_t channel);
typedef void (*AdcTimDmaRegisterConversionCompleteCallbackFunc)(void* adc_ptr, void (*callback)(void*, void*), void* user_data);
typedef void (*AdcTimDmaRegisterErrorCallbackFunc)(void* adc_ptr, void (*callback)(void*, uint32_t, void*), void* user_data);
typedef void (*AdcTimDmaStartSamplingFunc)(void* adc_ptr);
typedef void (*AdcTimDmaStopSamplingFunc)(void* adc_ptr);
typedef uint16_t* (*AdcTimDmaGetBufferFunc)(void* adc_ptr);
typedef bool (*AdcTimDmaIsSamplingCompleteFunc)(void* adc_ptr);
typedef bool (*AdcTimDmaSetTriggerFrequencyFunc)(void* adc_ptr, uint32_t freq_hz);

/* ADC定时器DMA库实例结构体 */
typedef struct {
    void* adc_driver_ptr;                      // 指向底层ADC硬件驱动的指针，用于访问ADC实例
    void* timer_ptr;                           // 指向底层硬件定时器的指针，用于访问定时器实例
    void* dma_channel_ptr;                     // 指向底层DMA通道的指针，用于访问DMA实例
    bool is_initialized;                        // 初始化标志
    bool is_sampling;                           // 采样状态
    uint32_t sample_count;                      // 采样计数
    uint32_t error_count;                       // 错误计数
    
    // 硬件操作函数指针 - 使用void*参数实现解耦
    AdcTimDmaCreateFunc create;                // 创建ADC实例函数指针
    AdcTimDmaInitFunc init;                    // 初始化ADC实例函数指针
    AdcTimDmaEnableChannelFunc enable_channel; // 启用通道函数指针
    AdcTimDmaRegisterConversionCompleteCallbackFunc register_conversion_complete_callback; // 注册转换完成回调函数指针
    AdcTimDmaRegisterErrorCallbackFunc register_error_callback; // 注册错误回调函数指针
    AdcTimDmaStartSamplingFunc start_sampling; // 启动采样函数指针
    AdcTimDmaStopSamplingFunc stop_sampling;   // 停止采样函数指针
    AdcTimDmaGetBufferFunc get_buffer;         // 获取缓冲区函数指针
    AdcTimDmaIsSamplingCompleteFunc is_sampling_complete; // 检查采样完成函数指针
    AdcTimDmaSetTriggerFrequencyFunc set_trigger_frequency; // 设置触发频率函数指针
    
    // 数据缓冲区
    uint16_t data_buffer[ADC_TIM_DMA_LIB_BUFFER_SIZE];
    uint32_t buffer_index;                     // 缓冲区索引
    bool buffer_overflow;                      // 缓冲区溢出标志
    
    // 回调函数
    AdcTimDmaDataReadyCallback data_ready_callback;
    AdcTimDmaErrorCallback error_callback;
    void* callback_user_data;                  // 用户数据
    
    // 配置参数
    uint32_t sample_interval_ms;               // 采样间隔(毫秒)
    uint32_t channel_count;                    // 通道数量
    uint32_t channel_mask;                     // 通道掩码
    
    // 统计信息
    uint32_t total_samples;                    // 总采样数
    uint32_t successful_samples;               // 成功采样数
    uint32_t failed_samples;                   // 失败采样数
    uint32_t last_sample_time;                 // 最后采样时间
} st_adc_tim_dma_lib;

/* 类型定义 */
typedef st_adc_tim_dma_lib* st_adc_tim_dma_lib_ptr;

/* 函数声明 */

/**
 * @brief 初始化ADC定时器DMA库实例
 * @details 创建并初始化ADC定时器DMA库实例
 * 
 * @param lib_ptr 指向库实例指针的指针
 * @param adc_id ADC实例ID
 * @param trigger_freq_hz 触发频率(Hz)
 * @param channel_mask ADC通道掩码
 * 
 * @return bool 成功返回true，失败返回false
 */
bool lib_adc_tim_dma_init(
    st_adc_tim_dma_lib_ptr* lib_ptr,
    uint8_t adc_id,
    uint32_t trigger_freq_hz,
    uint32_t channel_mask
);

/**
 * @brief 反初始化ADC定时器DMA库实例
 * @details 停止采样，释放资源
 * 
 * @param lib_ptr 库实例指针
 * 
 * @return bool 成功返回true，失败返回false
 */
bool lib_adc_tim_dma_deinit(st_adc_tim_dma_lib_ptr lib_ptr);

/**
 * @brief 设置硬件实例指针
 * @details 设置库实例使用的硬件实例指针，实现解耦
 * 
 * @param lib_ptr 库实例指针
 * @param adc_driver_ptr ADC驱动实例指针
 * @param timer_ptr 定时器实例指针
 * @param dma_channel_ptr DMA通道实例指针
 * 
 * @return bool 成功返回true，失败返回false
 */
bool lib_adc_tim_dma_set_hardware_instances(
    st_adc_tim_dma_lib_ptr lib_ptr,
    void* adc_driver_ptr,
    void* timer_ptr,
    void* dma_channel_ptr
);

/**
 * @brief 设置硬件操作函数指针
 * @details 设置库实例使用的硬件操作函数指针，实现解耦
 * 
 * @param lib_ptr 库实例指针
 * @param create 创建函数指针
 * @param init 初始化函数指针
 * @param enable_channel 启用通道函数指针
 * @param register_conversion_complete_callback 注册转换完成回调函数指针
 * @param register_error_callback 注册错误回调函数指针
 * @param start_sampling 启动采样函数指针
 * @param stop_sampling 停止采样函数指针
 * @param get_buffer 获取缓冲区函数指针
 * @param is_sampling_complete 检查采样完成函数指针
 * @param set_trigger_frequency 设置触发频率函数指针
 * 
 * @return bool 成功返回true，失败返回false
 */
bool lib_adc_tim_dma_set_driver_functions(
    st_adc_tim_dma_lib_ptr lib_ptr,
    AdcTimDmaCreateFunc create,
    AdcTimDmaInitFunc init,
    AdcTimDmaEnableChannelFunc enable_channel,
    AdcTimDmaRegisterConversionCompleteCallbackFunc register_conversion_complete_callback,
    AdcTimDmaRegisterErrorCallbackFunc register_error_callback,
    AdcTimDmaStartSamplingFunc start_sampling,
    AdcTimDmaStopSamplingFunc stop_sampling,
    AdcTimDmaGetBufferFunc get_buffer,
    AdcTimDmaIsSamplingCompleteFunc is_sampling_complete,
    AdcTimDmaSetTriggerFrequencyFunc set_trigger_frequency
);

/**
 * @brief 启动ADC定时器DMA采样
 * @details 启动定时器，开始周期性ADC采样
 * 
 * @param lib_ptr 库实例指针
 * 
 * @return bool 成功返回true，失败返回false
 */
bool lib_adc_tim_dma_start_sampling(st_adc_tim_dma_lib_ptr lib_ptr);

/**
 * @brief 停止ADC定时器DMA采样
 * @details 停止定时器，停止ADC采样
 * 
 * @param lib_ptr 库实例指针
 * 
 * @return bool 成功返回true，失败返回false
 */
bool lib_adc_tim_dma_stop_sampling(st_adc_tim_dma_lib_ptr lib_ptr);

/**
 * @brief 注册数据就绪回调函数
 * @details 注册ADC数据就绪时的回调函数
 * 
 * @param lib_ptr 库实例指针
 * @param callback 回调函数指针
 * @param user_data 用户数据
 */
void lib_adc_tim_dma_register_data_ready_callback(
    st_adc_tim_dma_lib_ptr lib_ptr,
    AdcTimDmaDataReadyCallback callback,
    void* user_data
);

/**
 * @brief 注册错误回调函数
 * @details 注册ADC或DMA错误时的回调函数
 * 
 * @param lib_ptr 库实例指针
 * @param callback 回调函数指针
 * @param user_data 用户数据
 */
void lib_adc_tim_dma_register_error_callback(
    st_adc_tim_dma_lib_ptr lib_ptr,
    AdcTimDmaErrorCallback callback,
    void* user_data
);

/**
 * @brief 获取最新ADC数据
 * @details 获取最新采集的ADC数据
 * 
 * @param lib_ptr 库实例指针
 * @param data 数据缓冲区指针
 * @param max_length 最大数据长度
 * 
 * @return uint32_t 实际数据长度
 */
uint32_t lib_adc_tim_dma_get_latest_data(
    st_adc_tim_dma_lib_ptr lib_ptr,
    uint16_t* data,
    uint32_t max_length
);

/**
 * @brief 检查是否有新数据
 * @details 检查是否有新的ADC数据可用
 * 
 * @param lib_ptr 库实例指针
 * 
 * @return bool true表示有新数据，false表示无新数据
 */
bool lib_adc_tim_dma_has_new_data(st_adc_tim_dma_lib_ptr lib_ptr);

/**
 * @brief 获取采样状态
 * @details 获取当前采样状态
 * 
 * @param lib_ptr 库实例指针
 * 
 * @return bool true表示正在采样，false表示停止采样
 */
bool lib_adc_tim_dma_is_sampling(st_adc_tim_dma_lib_ptr lib_ptr);

/**
 * @brief 获取采样统计信息
 * @details 获取采样统计信息
 * 
 * @param lib_ptr 库实例指针
 * @param total_samples 总采样数指针
 * @param successful_samples 成功采样数指针
 * @param failed_samples 失败采样数指针
 */
void lib_adc_tim_dma_get_statistics(
    st_adc_tim_dma_lib_ptr lib_ptr,
    uint32_t* total_samples,
    uint32_t* successful_samples,
    uint32_t* failed_samples
);

/**
 * @brief 设置采样间隔
 * @details 设置ADC采样间隔
 * 
 * @param lib_ptr 库实例指针
 * @param interval_ms 采样间隔(毫秒)
 * 
 * @return bool 成功返回true，失败返回false
 */
bool lib_adc_tim_dma_set_sample_interval(
    st_adc_tim_dma_lib_ptr lib_ptr,
    uint32_t interval_ms
);

/**
 * @brief 获取采样间隔
 * @details 获取当前ADC采样间隔
 * 
 * @param lib_ptr 库实例指针
 * 
 * @return uint32_t 当前采样间隔(毫秒)
 */
uint32_t lib_adc_tim_dma_get_sample_interval(st_adc_tim_dma_lib_ptr lib_ptr);

/**
 * @brief 重置统计信息
 * @details 重置所有统计计数器
 * 
 * @param lib_ptr 库实例指针
 */
void lib_adc_tim_dma_reset_statistics(st_adc_tim_dma_lib_ptr lib_ptr);

/**
 * @brief 获取通道信息
 * @details 获取ADC通道配置信息
 * 
 * @param lib_ptr 库实例指针
 * @param channel_mask 通道掩码指针
 * @param channel_count 通道数量指针
 */
void lib_adc_tim_dma_get_channel_info(
    st_adc_tim_dma_lib_ptr lib_ptr,
    uint32_t* channel_mask,
    uint32_t* channel_count
);

/**
 * @brief 检查缓冲区溢出
 * @details 检查是否发生过缓冲区溢出
 * 
 * @param lib_ptr 库实例指针
 * 
 * @return bool true表示发生过溢出，false表示无溢出
 */
bool lib_adc_tim_dma_has_buffer_overflow(st_adc_tim_dma_lib_ptr lib_ptr);

/**
 * @brief 清除缓冲区溢出标志
 * @details 清除缓冲区溢出标志
 * 
 * @param lib_ptr 库实例指针
 */
void lib_adc_tim_dma_clear_buffer_overflow(st_adc_tim_dma_lib_ptr lib_ptr);

#ifdef __cplusplus
}
#endif

#endif // LIB_ADC_TIM_DMA_H
