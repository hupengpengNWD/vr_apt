/**
  ******************************************************************************
  * @file:    drv_adc_tim_dma.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#ifndef DRV_ADC_TIM_DMA_H
#define DRV_ADC_TIM_DMA_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32g4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 宏定义 */
#define ADC_TIM_DMA_MAX_INSTANCES     3   // 最大ADC实例数量
#define ADC_TIM_DMA_BUFFER_SIZE       32  // DMA缓冲区大小

/* 错误代码枚举 */
typedef enum {
    ADC_TIM_DMA_ERROR_NONE = 0,           // 无错误
    ADC_TIM_DMA_ERROR_INVALID_CONFIG,     // 无效配置
    ADC_TIM_DMA_ERROR_INIT_FAILED,        // 初始化失败
    ADC_TIM_DMA_ERROR_TIMER_CONFIG,       // 定时器配置失败
    ADC_TIM_DMA_ERROR_ADC_CONFIG,         // ADC配置失败
    ADC_TIM_DMA_ERROR_DMA_CONFIG,         // DMA配置失败
    ADC_TIM_DMA_ERROR_ALREADY_RUNNING,    // 已经在运行
    ADC_TIM_DMA_ERROR_NOT_INITIALIZED,    // 未初始化
    ADC_TIM_DMA_ERROR_INVALID_PARAM,      // 无效参数
    ADC_TIM_DMA_ERROR_INVALID_PIN         // 无效引脚
} et_adcTimDmaError;

/* ADC实例ID枚举 */
typedef enum {
    AdcTim0 = 0,                          // ADC1
    AdcTim1,                              // ADC2
    AdcTim2                               // ADC3
} et_AdcTimDma_id;

/* 错误详情结构体 */
typedef struct {
    et_adcTimDmaError error_code;         // 错误代码
    const char* function_name;            // 函数名
    const char* file_name;                // 文件名
    uint32_t line_number;                 // 行号
    const char* error_message;            // 错误消息
} st_adcTimDmaErrorDetail;

/* ADC定时器DMA实例结构体 */
typedef struct {
    et_AdcTimDma_id adc_id;               // ADC实例ID
    TIM_TypeDef* timer;                   // 定时器实例
    uint32_t trigger_freq_hz;             // 触发频率(Hz)
    ADC_HandleTypeDef* adc_handle;        // ADC句柄
    DMA_HandleTypeDef* dma_handle;        // DMA句柄
    uint32_t channel_mask;                // ADC通道掩码
    uint8_t channel_count;                // 通道数量
    uint16_t* dma_buffer;                 // DMA缓冲区
    uint32_t buffer_size;                 // 缓冲区大小
    bool is_initialized;                  // 初始化标志
    bool is_sampling;                     // 采样状态
    uint32_t sample_count;                // 采样计数
    uint32_t error_count;                 // 错误计数
    
    // 回调函数
    void (*conversion_complete_callback)(void* adc_ptr, void* arg);
    void (*error_callback)(void* adc_ptr, uint32_t err, void* arg);
    void* callback_user_data;             // 用户数据
} st_adc_tim_dma;

/* 类型定义 */
typedef st_adc_tim_dma* st_adc_tim_dma_ptr;

/* 函数声明 */

/**
 * @brief 硬件初始化ADC定时器DMA
 * @details 配置定时器、ADC和DMA，建立定时器触发ADC采样的机制
 * 
 * @note 初始化流程：
 *       1. 验证输入参数的有效性
 *       2. 配置定时器为PWM模式，设置触发频率
 *       3. 配置ADC为外部触发模式，触发源为定时器
 *       4. 配置DMA为循环模式，自动传输ADC数据
 *       5. 启用相关中断
 * 
 * @param timer 使用的定时器 (如TIM2, TIM3等)
 * @param trigger_freq_hz 触发频率 (Hz)
 * @param dma_channel DMA通道 (如DMA1_Channel1)
 * @param adc_instance ADC实例 (如ADC1, ADC2等)
 * @param channel_mask ADC通道掩码 (如(1<<0)|(1<<1)表示通道0和1)
 * 
 * @return et_adcTimDmaError 成功返回ADC_TIM_DMA_ERROR_NONE，失败返回相应的错误代码
 */
et_adcTimDmaError drv_adc_tim_dma_hw_init(
    TIM_TypeDef* timer,
    uint32_t trigger_freq_hz,
    DMA_Channel_TypeDef* dma_channel,
    ADC_TypeDef* adc_instance,
    uint32_t channel_mask
);

/**
 * @brief 创建ADC定时器DMA实例
 * @details 创建并初始化ADC定时器DMA实例
 * 
 * @param adc_ptr 指向ADC实例指针的指针
 * @param adc_id ADC实例ID
 * @param timer 定时器实例
 * @param trigger_freq_hz 触发频率(Hz)
 * 
 * @return et_adcTimDmaError 成功返回ADC_TIM_DMA_ERROR_NONE，失败返回相应的错误代码
 */
et_adcTimDmaError drv_adc_tim_dma_create(
    st_adc_tim_dma_ptr* adc_ptr,
    et_AdcTimDma_id adc_id,
    TIM_TypeDef* timer,
    uint32_t trigger_freq_hz
);

/**
 * @brief 初始化ADC定时器DMA实例
 * @details 初始化ADC参数和DMA配置
 * 
 * @param adc_ptr ADC实例指针
 * @param resolution ADC分辨率
 * @param sample_time ADC采样时间
 * 
 * @return et_adcTimDmaError 成功返回ADC_TIM_DMA_ERROR_NONE，失败返回相应的错误代码
 */
et_adcTimDmaError drv_adc_tim_dma_init(
    st_adc_tim_dma_ptr adc_ptr,
    uint32_t resolution,
    uint32_t sample_time
);

/**
 * @brief 反初始化ADC定时器DMA实例
 * @details 停止采样，释放资源
 * 
 * @param adc_ptr ADC实例指针
 * 
 * @return et_adcTimDmaError 成功返回ADC_TIM_DMA_ERROR_NONE，失败返回相应的错误代码
 */
et_adcTimDmaError drv_adc_tim_dma_deinit(st_adc_tim_dma_ptr adc_ptr);

// 句柄获取函数
DMA_HandleTypeDef* drv_adc_tim_dma_get_dma_handle(et_AdcTimDma_id adc_id);
ADC_HandleTypeDef* drv_adc_tim_dma_get_adc_handle(et_AdcTimDma_id adc_id);

/**
 * @brief 启动ADC定时器DMA采样
 * @details 启动定时器，开始周期性ADC采样
 * 
 * @param adc_ptr ADC实例指针
 * 
 * @return et_adcTimDmaError 成功返回ADC_TIM_DMA_ERROR_NONE，失败返回相应的错误代码
 */
et_adcTimDmaError drv_adc_tim_dma_start_sampling(st_adc_tim_dma_ptr adc_ptr);

/**
 * @brief 停止ADC定时器DMA采样
 * @details 停止定时器，停止ADC采样
 * 
 * @param adc_ptr ADC实例指针
 * 
 * @return et_adcTimDmaError 成功返回ADC_TIM_DMA_ERROR_NONE，失败返回相应的错误代码
 */
et_adcTimDmaError drv_adc_tim_dma_stop_sampling(st_adc_tim_dma_ptr adc_ptr);

/**
 * @brief 启用ADC通道
 * @details 启用指定的ADC通道进行采样
 * 
 * @param adc_ptr ADC实例指针
 * @param channel ADC通道号
 * 
 * @return et_adcTimDmaError 成功返回ADC_TIM_DMA_ERROR_NONE，失败返回相应的错误代码
 */
et_adcTimDmaError drv_adc_tim_dma_enable_channel(
    st_adc_tim_dma_ptr adc_ptr,
    uint8_t channel
);

/**
 * @brief 禁用ADC通道
 * @details 禁用指定的ADC通道
 * 
 * @param adc_ptr ADC实例指针
 * @param channel ADC通道号
 * 
 * @return et_adcTimDmaError 成功返回ADC_TIM_DMA_ERROR_NONE，失败返回相应的错误代码
 */
et_adcTimDmaError drv_adc_tim_dma_disable_channel(
    st_adc_tim_dma_ptr adc_ptr,
    uint8_t channel
);

/**
 * @brief 获取DMA缓冲区指针
 * @details 返回DMA缓冲区的指针，用于读取ADC数据
 * 
 * @param adc_ptr ADC实例指针
 * 
 * @return uint16_t* DMA缓冲区指针，失败返回NULL
 */
uint16_t* drv_adc_tim_dma_get_buffer(st_adc_tim_dma_ptr adc_ptr);

/**
 * @brief 检查采样是否完成
 * @details 检查当前采样周期是否完成
 * 
 * @param adc_ptr ADC实例指针
 * 
 * @return bool true表示采样完成，false表示采样中
 */
bool drv_adc_tim_dma_is_sampling_complete(st_adc_tim_dma_ptr adc_ptr);

/**
 * @brief 获取采样状态
 * @details 获取当前采样状态
 * 
 * @param adc_ptr ADC实例指针
 * 
 * @return bool true表示正在采样，false表示停止采样
 */
bool drv_adc_tim_dma_is_sampling(st_adc_tim_dma_ptr adc_ptr);

/**
 * @brief 获取采样计数
 * @details 获取自启动以来的采样次数
 * 
 * @param adc_ptr ADC实例指针
 * 
 * @return uint32_t 采样次数
 */
uint32_t drv_adc_tim_dma_get_sample_count(st_adc_tim_dma_ptr adc_ptr);

/**
 * @brief 注册转换完成回调函数
 * @details 注册ADC转换完成时的回调函数
 * 
 * @param adc_ptr ADC实例指针
 * @param callback 回调函数指针
 * @param user_data 用户数据
 */
void drv_adc_tim_dma_register_conversion_complete_callback(
    st_adc_tim_dma_ptr adc_ptr,
    void (*callback)(void* adc_ptr, void* arg),
    void* user_data
);

/**
 * @brief 注册错误回调函数
 * @details 注册ADC或DMA错误时的回调函数
 * 
 * @param adc_ptr ADC实例指针
 * @param callback 回调函数指针
 * @param user_data 用户数据
 */
void drv_adc_tim_dma_register_error_callback(
    st_adc_tim_dma_ptr adc_ptr,
    void (*callback)(void* adc_ptr, uint32_t err, void* arg),
    void* user_data
);

/**
 * @brief 设置定时器触发频率
 * @details 动态调整定时器触发频率
 * 
 * @param adc_ptr ADC实例指针
 * @param freq_hz 新的触发频率(Hz)
 * 
 * @return et_adcTimDmaError 成功返回ADC_TIM_DMA_ERROR_NONE，失败返回相应的错误代码
 */
et_adcTimDmaError drv_adc_tim_dma_set_trigger_frequency(
    st_adc_tim_dma_ptr adc_ptr,
    uint32_t freq_hz
);

/**
 * @brief 获取定时器触发频率
 * @details 获取当前定时器触发频率
 * 
 * @param adc_ptr ADC实例指针
 * 
 * @return uint32_t 当前触发频率(Hz)
 */
uint32_t drv_adc_tim_dma_get_trigger_frequency(st_adc_tim_dma_ptr adc_ptr);

/**
 * @brief 获取最后一次错误详情
 * @details 返回ADC定时器DMA模块最后一次操作的错误信息
 * 
 * @return st_adcTimDmaErrorDetail 错误详情结构体
 */
st_adcTimDmaErrorDetail drv_adc_tim_dma_get_last_error(void);

// 供库层直接赋值的硬件操作函数声明
void drv_adc_tim_dma_create_impl(void* adc_ptr, et_AdcTimDma_id adc_id, TIM_TypeDef* timer, uint32_t trigger_freq_hz);
void drv_adc_tim_dma_init_impl(void* adc_ptr, uint32_t resolution, uint32_t sample_time);
void drv_adc_tim_dma_enable_channel_impl(void* adc_ptr, uint8_t channel);
void drv_adc_tim_dma_register_conversion_complete_callback_impl(void* adc_ptr, void (*callback)(void*, void*), void* user_data);
void drv_adc_tim_dma_register_error_callback_impl(void* adc_ptr, void (*callback)(void*, uint32_t, void*), void* user_data);
void drv_adc_tim_dma_start_sampling_impl(void* adc_ptr);
void drv_adc_tim_dma_stop_sampling_impl(void* adc_ptr);
uint16_t* drv_adc_tim_dma_get_buffer_impl(void* adc_ptr);
bool drv_adc_tim_dma_is_sampling_complete_impl(void* adc_ptr);
bool drv_adc_tim_dma_set_trigger_frequency_impl(void* adc_ptr, uint32_t freq_hz);

#ifdef __cplusplus
}
#endif

#endif // DRV_ADC_TIM_DMA_H
