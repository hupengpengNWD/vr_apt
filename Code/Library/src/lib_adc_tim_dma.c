/**
  ******************************************************************************
  * @file:    lib_adc_tim_dma.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "lib_adc_tim_dma.h"
#include <string.h>
#include <stdlib.h>

/* 静态库实例数组 */
static st_adc_tim_dma_lib static_lib_instances[ADC_TIM_DMA_LIB_MAX_INSTANCES] = {0};

/* 实例使用状态跟踪 */
static bool lib_instance_used[ADC_TIM_DMA_LIB_MAX_INSTANCES] = {false};

/* 私有函数声明 */
// 无私有函数声明

/**
 * @brief 初始化ADC定时器DMA库实例
 * @details 此函数用于初始化ADC定时器DMA库实例，分配静态实例并设置基本参数
 * @param lib_ptr 输出参数，返回初始化的库实例指针
 * @param adc_id ADC实例ID，用于标识不同的ADC实例
 * @param trigger_freq_hz 触发频率，单位为Hz
 * @param channel_mask 通道掩码，使用位掩码选择要启用的ADC通道
 * @return bool 返回true表示成功，false表示失败
 * @note 此函数会分配静态实例，调用者不需要手动释放内存
 * @see st_adc_tim_dma_lib_ptr
 */
bool lib_adc_tim_dma_init(
    st_adc_tim_dma_lib_ptr* lib_ptr,
    uint8_t adc_id,
    uint32_t trigger_freq_hz,
    uint32_t channel_mask
) {
    if (!lib_ptr || adc_id >= ADC_TIM_DMA_LIB_MAX_INSTANCES || 
        trigger_freq_hz == 0 || channel_mask == 0) {
        return false;
    }
    
    // 检查实例是否已经被使用
    if (lib_instance_used[adc_id]) {
        return false;
    }
    
    // 分配静态实例
    st_adc_tim_dma_lib_ptr new_lib_ptr = &static_lib_instances[adc_id];
    if (!new_lib_ptr) {
        return false;
    }
    
    // 初始化库实例
    memset(new_lib_ptr, 0, sizeof(st_adc_tim_dma_lib));
    new_lib_ptr->is_initialized = false;
    new_lib_ptr->is_sampling = false;
    new_lib_ptr->sample_count = 0;
    new_lib_ptr->error_count = 0;
    new_lib_ptr->buffer_index = 0;
    new_lib_ptr->buffer_overflow = false;
    new_lib_ptr->sample_interval_ms = 1000 / trigger_freq_hz;  // 转换为毫秒
    new_lib_ptr->channel_count = __builtin_popcount(channel_mask);
    new_lib_ptr->channel_mask = channel_mask;
    new_lib_ptr->total_samples = 0;
    new_lib_ptr->successful_samples = 0;
    new_lib_ptr->failed_samples = 0;
    new_lib_ptr->last_sample_time = 0;
    
    // 设置输出指针
    *lib_ptr = new_lib_ptr;
    
    // 标记实例为已使用
    lib_instance_used[adc_id] = true;
    
    return true;
}

/**
 * @brief 反初始化ADC定时器DMA库实例
 * @details 此函数用于反初始化ADC定时器DMA库实例，停止采样并释放资源
 * @param lib_ptr 库实例指针
 * @return bool 返回true表示成功，false表示失败
 * @note 此函数会停止采样并清理驱动层实例，重置实例状态
 * @see st_adc_tim_dma_lib_ptr
 */
bool lib_adc_tim_dma_deinit(st_adc_tim_dma_lib_ptr lib_ptr) {
    if (!lib_ptr) {
        return false;
    }
    
    // 停止采样
    if (lib_ptr->is_sampling) {
        if (lib_ptr->stop_sampling) {
            lib_ptr->stop_sampling(lib_ptr->adc_driver_ptr);
        }
        lib_ptr->is_sampling = false;
    }
    
    // 清理驱动层实例
    if (lib_ptr->adc_driver_ptr) {
        // 这里可以调用驱动层的销毁函数，如果有的话
        lib_ptr->adc_driver_ptr = NULL;
    }
    
    // 重置实例
    memset(lib_ptr, 0, sizeof(st_adc_tim_dma_lib));
    
    // 从全局数组移除
    for (int i = 0; i < ADC_TIM_DMA_LIB_MAX_INSTANCES; i++) {
        if (&static_lib_instances[i] == lib_ptr) {
            lib_instance_used[i] = false;
            break;
        }
    }
    
    return true;
}

/**
 * @brief 设置硬件实例指针
 * @details 此函数用于设置库实例的硬件实例指针，包括ADC驱动、定时器和DMA通道
 * @param lib_ptr 库实例指针
 * @param adc_driver_ptr ADC驱动实例指针
 * @param timer_ptr 定时器实例指针
 * @param dma_channel_ptr DMA通道实例指针
 * @return bool 返回true表示成功，false表示失败
 * @note 此函数用于库层与驱动层的解耦，设置硬件抽象层的指针
 * @see st_adc_tim_dma_lib_ptr
 */
bool lib_adc_tim_dma_set_hardware_instances(
    st_adc_tim_dma_lib_ptr lib_ptr,
    void* adc_driver_ptr,
    void* timer_ptr,
    void* dma_channel_ptr
) {
    if (!lib_ptr) {
        return false;
    }
    
    lib_ptr->adc_driver_ptr = adc_driver_ptr;
    lib_ptr->timer_ptr = timer_ptr;
    lib_ptr->dma_channel_ptr = dma_channel_ptr;
    
    return true;
}

/**
 * @brief 启动ADC定时器DMA采样
 * @details 此函数用于启动ADC定时器DMA采样，通过驱动层函数指针调用启动采样
 * @param lib_ptr 库实例指针
 * @return bool 返回true表示成功，false表示失败
 * @note 此函数会检查实例是否已初始化，如果已在采样则直接返回成功
 * @see st_adc_tim_dma_lib_ptr
 */
bool lib_adc_tim_dma_start_sampling(st_adc_tim_dma_lib_ptr lib_ptr) {
    if (!lib_ptr || !lib_ptr->is_initialized || !lib_ptr->adc_driver_ptr) {
        return false;
    }
    
    if (lib_ptr->is_sampling) {
        return true;  // 已经在采样
    }
    
    // 启动驱动层采样
    lib_ptr->start_sampling(lib_ptr->adc_driver_ptr);
    
    lib_ptr->is_sampling = true;
    lib_ptr->last_sample_time = 0;  // 重置时间
    
    return true;
}

/**
 * @brief 停止ADC定时器DMA采样
 * @details 此函数用于停止ADC定时器DMA采样，通过驱动层函数指针调用停止采样
 * @param lib_ptr 库实例指针
 * @return bool 返回true表示成功，false表示失败
 * @note 此函数会检查实例是否在采样，如果已停止则直接返回成功
 * @see st_adc_tim_dma_lib_ptr
 */
bool lib_adc_tim_dma_stop_sampling(st_adc_tim_dma_lib_ptr lib_ptr) {
    if (!lib_ptr || !lib_ptr->adc_driver_ptr) {
        return false;
    }
    
    if (!lib_ptr->is_sampling) {
        return true;  // 已经停止
    }
    
    // 停止驱动层采样
    if (lib_ptr->stop_sampling) {
        lib_ptr->stop_sampling(lib_ptr->adc_driver_ptr);
    }
    lib_ptr->is_sampling = false;
    
    lib_ptr->is_sampling = false;
    
    return true;
}

/**
 * @brief 注册数据就绪回调函数
 * @details 此函数用于注册ADC数据就绪时的回调函数，当有新数据时会调用此回调
 * @param lib_ptr 库实例指针
 * @param callback 数据就绪回调函数指针
 * @param user_data 用户数据指针，会传递给回调函数
 * @return void 无返回值
 * @note 此函数用于设置数据就绪通知机制，支持异步数据处理
 * @see st_adc_tim_dma_lib_ptr, AdcTimDmaDataReadyCallback
 */
void lib_adc_tim_dma_register_data_ready_callback(
    st_adc_tim_dma_lib_ptr lib_ptr,
    AdcTimDmaDataReadyCallback callback,
    void* user_data
) {
    if (lib_ptr) {
        lib_ptr->data_ready_callback = callback;
        lib_ptr->callback_user_data = user_data;
    }
}

/**
 * @brief 注册错误回调函数
 * @details 此函数用于注册ADC错误时的回调函数，当发生错误时会调用此回调
 * @param lib_ptr 库实例指针
 * @param callback 错误回调函数指针
 * @param user_data 用户数据指针，会传递给回调函数
 * @return void 无返回值
 * @note 此函数用于设置错误通知机制，支持错误处理和日志记录
 * @see st_adc_tim_dma_lib_ptr, AdcTimDmaErrorCallback
 */
void lib_adc_tim_dma_register_error_callback(
    st_adc_tim_dma_lib_ptr lib_ptr,
    AdcTimDmaErrorCallback callback,
    void* user_data
) {
    if (lib_ptr) {
        lib_ptr->error_callback = callback;
        lib_ptr->callback_user_data = user_data;
    }
}

/**
 * @brief 获取最新ADC数据
 * @details 此函数用于从驱动层获取最新的ADC数据，并复制到用户提供的缓冲区
 * @param lib_ptr 库实例指针
 * @param data 输出缓冲区指针，用于存储ADC数据
 * @param max_length 缓冲区最大长度，以uint16_t为单位
 * @return uint32_t 返回实际获取的数据长度，0表示失败
 * @note 此函数会从驱动层获取数据并复制到用户缓冲区，支持数据长度限制
 * @see st_adc_tim_dma_lib_ptr
 */
uint32_t lib_adc_tim_dma_get_latest_data(
    st_adc_tim_dma_lib_ptr lib_ptr,
    uint16_t* data,
    uint32_t max_length
) {
    if (!lib_ptr || !data || max_length == 0) {
        return 0;
    }
    
    // 从驱动层获取数据
    uint16_t* driver_buffer = lib_ptr->get_buffer(lib_ptr->adc_driver_ptr);
    if (!driver_buffer) {
        return 0;
    }
    
    // 计算实际数据长度
    uint32_t actual_length = lib_ptr->channel_count;
    if (actual_length > max_length) {
        actual_length = max_length;
    }
    
    // 复制数据
    memcpy(data, driver_buffer, actual_length * sizeof(uint16_t));
    
    return actual_length;
}

/**
 * @brief 检查是否有新数据
 * @details 此函数用于检查是否有新的ADC数据可用，通过驱动层函数检查采样完成状态
 * @param lib_ptr 库实例指针
 * @return bool 返回true表示有新数据，false表示无新数据
 * @note 此函数会优先检查驱动层的采样完成状态，如果没有则检查库层的采样状态
 * @see st_adc_tim_dma_lib_ptr
 */
bool lib_adc_tim_dma_has_new_data(st_adc_tim_dma_lib_ptr lib_ptr) {
    if (!lib_ptr || !lib_ptr->adc_driver_ptr) {
        return false;
    }
    
    // 检查驱动层是否有新数据
    if (lib_ptr->is_sampling_complete) {
        return lib_ptr->is_sampling_complete(lib_ptr->adc_driver_ptr);
    }
    return lib_ptr->is_sampling;
}

/**
 * @brief 获取采样状态
 * @details 此函数用于获取ADC的当前采样状态，返回是否正在采样
 * @param lib_ptr 库实例指针
 * @return bool 返回true表示正在采样，false表示未在采样
 * @note 此函数直接返回库层的采样状态标志
 * @see st_adc_tim_dma_lib_ptr
 */
bool lib_adc_tim_dma_is_sampling(st_adc_tim_dma_lib_ptr lib_ptr) {
    if (!lib_ptr) {
        return false;
    }
    return lib_ptr->is_sampling;
}

/**
 * @brief 获取采样统计信息
 * @details 此函数用于获取ADC采样的统计信息，包括总采样数、成功采样数和失败采样数
 * @param lib_ptr 库实例指针
 * @param total_samples 输出参数，总采样数
 * @param successful_samples 输出参数，成功采样数
 * @param failed_samples 输出参数，失败采样数
 * @return void 无返回值
 * @note 此函数用于性能监控和调试，所有输出参数都是可选的
 * @see st_adc_tim_dma_lib_ptr
 */
void lib_adc_tim_dma_get_statistics(
    st_adc_tim_dma_lib_ptr lib_ptr,
    uint32_t* total_samples,
    uint32_t* successful_samples,
    uint32_t* failed_samples
) {
    if (!lib_ptr) {
        return;
    }
    
    if (total_samples) {
        *total_samples = lib_ptr->total_samples;
    }
    if (successful_samples) {
        *successful_samples = lib_ptr->successful_samples;
    }
    if (failed_samples) {
        *failed_samples = lib_ptr->failed_samples;
    }
}

/**
 * @brief 设置采样间隔
 * @details 此函数用于动态设置ADC的采样间隔，会重新配置驱动层的触发频率
 * @param lib_ptr 库实例指针
 * @param interval_ms 采样间隔，单位为毫秒
 * @return bool 返回true表示成功，false表示失败
 * @note 此函数会先停止采样，更新频率后重新启动采样，保持采样连续性
 * @see st_adc_tim_dma_lib_ptr
 */
bool lib_adc_tim_dma_set_sample_interval(
    st_adc_tim_dma_lib_ptr lib_ptr,
    uint32_t interval_ms
) {
    if (!lib_ptr || interval_ms == 0) {
        return false;
    }
    
    // 计算新的触发频率
    uint32_t new_freq_hz = 1000 / interval_ms;
    
    // 如果正在采样，需要先停止
    bool was_sampling = lib_ptr->is_sampling;
    if (was_sampling) {
        lib_adc_tim_dma_stop_sampling(lib_ptr);
    }
    
    // 更新驱动层频率
    if (lib_ptr->set_trigger_frequency) {
        bool result = lib_ptr->set_trigger_frequency(
            lib_ptr->adc_driver_ptr,
            new_freq_hz
        );
        
        if (result) {
            lib_ptr->sample_interval_ms = interval_ms;
            
            // 如果之前在采样，重新启动
            if (was_sampling) {
                lib_adc_tim_dma_start_sampling(lib_ptr);
            }
            
            return true;
        }
    }
    
    return false;
}

/**
 * @brief 获取采样间隔
 * @details 此函数用于获取ADC当前的采样间隔
 * @param lib_ptr 库实例指针
 * @return uint32_t 返回当前的采样间隔，单位为毫秒
 * @note 如果库实例无效，返回0
 * @see st_adc_tim_dma_lib_ptr
 */
uint32_t lib_adc_tim_dma_get_sample_interval(st_adc_tim_dma_lib_ptr lib_ptr) {
    if (!lib_ptr) {
        return 0;
    }
    return lib_ptr->sample_interval_ms;
}

/**
 * @brief 重置统计信息
 * @details 此函数用于重置ADC采样的所有统计信息，包括采样计数和错误计数
 * @param lib_ptr 库实例指针
 * @return void 无返回值
 * @note 此函数用于重新开始统计，所有计数器都会被清零
 * @see st_adc_tim_dma_lib_ptr
 */
void lib_adc_tim_dma_reset_statistics(st_adc_tim_dma_lib_ptr lib_ptr) {
    if (!lib_ptr) {
        return;
    }
    
    lib_ptr->total_samples = 0;
    lib_ptr->successful_samples = 0;
    lib_ptr->failed_samples = 0;
    lib_ptr->error_count = 0;
    lib_ptr->buffer_overflow = false;
}

/**
 * @brief 获取通道信息
 * @details 此函数用于获取ADC的通道配置信息，包括通道掩码和通道数量
 * @param lib_ptr 库实例指针
 * @param channel_mask 输出参数，通道掩码
 * @param channel_count 输出参数，通道数量
 * @return void 无返回值
 * @note 此函数用于查询ADC的通道配置，所有输出参数都是可选的
 * @see st_adc_tim_dma_lib_ptr
 */
void lib_adc_tim_dma_get_channel_info(
    st_adc_tim_dma_lib_ptr lib_ptr,
    uint32_t* channel_mask,
    uint32_t* channel_count
) {
    if (!lib_ptr) {
        return;
    }
    
    if (channel_mask) {
        *channel_mask = lib_ptr->channel_mask;
    }
    if (channel_count) {
        *channel_count = lib_ptr->channel_count;
    }
}

/**
 * @brief 检查缓冲区溢出
 * @details 此函数用于检查ADC缓冲区是否发生溢出
 * @param lib_ptr 库实例指针
 * @return bool 返回true表示缓冲区溢出，false表示无溢出
 * @note 此函数用于检测数据丢失情况，如果库实例无效则返回false
 * @see st_adc_tim_dma_lib_ptr
 */
bool lib_adc_tim_dma_has_buffer_overflow(st_adc_tim_dma_lib_ptr lib_ptr) {
    if (!lib_ptr) {
        return false;
    }
    return lib_ptr->buffer_overflow;
}

/**
 * @brief 清除缓冲区溢出标志
 * @details 此函数用于清除ADC缓冲区的溢出标志，重置溢出状态
 * @param lib_ptr 库实例指针
 * @return void 无返回值
 * @note 此函数用于清除溢出标志，如果库实例无效则不执行任何操作
 * @see st_adc_tim_dma_lib_ptr
 */
void lib_adc_tim_dma_clear_buffer_overflow(st_adc_tim_dma_lib_ptr lib_ptr) {
    if (!lib_ptr) {
        return;
    }
    lib_ptr->buffer_overflow = false;
}

/* 私有函数实现 */

/**
 * @brief 设置硬件操作函数指针
 * @details 此函数用于设置库实例的驱动层函数指针，实现库层与驱动层的解耦
 * @param lib_ptr 库实例指针
 * @param create 创建ADC实例的函数指针
 * @param init 初始化ADC实例的函数指针
 * @param enable_channel 启用ADC通道的函数指针
 * @param register_conversion_complete_callback 注册转换完成回调的函数指针
 * @param register_error_callback 注册错误回调的函数指针
 * @param start_sampling 开始采样的函数指针
 * @param stop_sampling 停止采样的函数指针
 * @param get_buffer 获取缓冲区的函数指针
 * @param is_sampling_complete 检查采样是否完成的函数指针
 * @param set_trigger_frequency 设置触发频率的函数指针
 * @return bool 返回true表示成功，false表示失败
 * @note 此函数用于设置所有必要的驱动层函数指针，必须在使用库功能之前调用
 * @see st_adc_tim_dma_lib_ptr, AdcTimDmaCreateFunc, AdcTimDmaInitFunc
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
) {
    if (!lib_ptr || !create || !init || !enable_channel || 
        !register_conversion_complete_callback || !register_error_callback || !start_sampling ||
        !get_buffer || !is_sampling_complete || !set_trigger_frequency) {
        return false;
    }
    
    lib_ptr->create = create;
    lib_ptr->init = init;
    lib_ptr->enable_channel = enable_channel;
    lib_ptr->register_conversion_complete_callback = register_conversion_complete_callback;
    lib_ptr->register_error_callback = register_error_callback;
    lib_ptr->start_sampling = start_sampling;
    lib_ptr->stop_sampling = stop_sampling;
    lib_ptr->get_buffer = get_buffer;
    lib_ptr->is_sampling_complete = is_sampling_complete;
    lib_ptr->set_trigger_frequency = set_trigger_frequency;
    
    return true;
}

/*---End of File----------------------------------------------------*/
