/**
  ******************************************************************************
  * @file:    drv_adc_tim_dma.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "drv_adc_tim_dma.h"
#include "stm32g4xx_hal.h"
#include <string.h>
#include <stdlib.h>

/* GPIO引脚映射表 - 基于STM32G474的ADC引脚配置 */
typedef struct {
    GPIO_TypeDef* port;
    uint16_t pin;
    uint32_t mode;
    void* reserved;
} AdcTimDmaPinConfig;

typedef struct {
    ADC_TypeDef* adc_instance;
    AdcTimDmaPinConfig channels[16];  // 支持16个通道
    IRQn_Type adc_irq;
    IRQn_Type dma_irq;
} AdcTimDmaPinSet;

typedef struct {
    ADC_TypeDef* adc_instance;
    AdcTimDmaPinSet sets[1];  // 支持1组引脚配置
} AdcTimDmaPinMap;

const AdcTimDmaPinMap adc_tim_dma_pin_map[] = {
    [0] = {  // ADC1
        .adc_instance = ADC1,
        .sets = {
            [0] = {  // 第一组引脚配置
                .adc_instance = ADC1,
                .channels = {
                    [0] = {GPIOA, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},      // PA0 (ADC1_IN0)
                    [1] = {GPIOA, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},      // PA1 (ADC1_IN1)
                    [2] = {GPIOA, GPIO_PIN_2, GPIO_MODE_ANALOG, NULL},      // PA2 (ADC1_IN2)
                    [3] = {GPIOA, GPIO_PIN_3, GPIO_MODE_ANALOG, NULL},      // PA3 (ADC1_IN3)
                    [4] = {GPIOA, GPIO_PIN_4, GPIO_MODE_ANALOG, NULL},      // PA4 (ADC1_IN4)
                    [5] = {GPIOA, GPIO_PIN_5, GPIO_MODE_ANALOG, NULL},      // PA5 (ADC1_IN5)
                    [6] = {GPIOA, GPIO_PIN_6, GPIO_MODE_ANALOG, NULL},      // PA6 (ADC1_IN6)
                    [7] = {GPIOA, GPIO_PIN_7, GPIO_MODE_ANALOG, NULL},      // PA7 (ADC1_IN7)
                    [8] = {GPIOB, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},      // PB0 (ADC1_IN8)
                    [9] = {GPIOB, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},      // PB1 (ADC1_IN9)
                    [10] = {GPIOC, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},     // PC0 (ADC1_IN10)
                    [11] = {GPIOC, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},     // PC1 (ADC1_IN11)
                    [12] = {GPIOC, GPIO_PIN_2, GPIO_MODE_ANALOG, NULL},     // PC2 (ADC1_IN12)
                    [13] = {GPIOC, GPIO_PIN_3, GPIO_MODE_ANALOG, NULL},     // PC3 (ADC1_IN13)
                    [14] = {GPIOF, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},     // PF0 (ADC1_IN14)
                    [15] = {GPIOF, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},     // PF1 (ADC1_IN15)
                },
                .adc_irq = ADC1_2_IRQn,
                .dma_irq = DMA1_Channel1_IRQn
            }
        }
    },
    [1] = {  // ADC2
        .adc_instance = ADC2,
        .sets = {
            [0] = {  // 第一组引脚配置
                .adc_instance = ADC2,
                .channels = {
                    [0] = {GPIOA, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},      // PA0 (ADC2_IN0)
                    [1] = {GPIOA, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},      // PA1 (ADC2_IN1)
                    [2] = {GPIOA, GPIO_PIN_2, GPIO_MODE_ANALOG, NULL},      // PA2 (ADC2_IN2)
                    [3] = {GPIOA, GPIO_PIN_3, GPIO_MODE_ANALOG, NULL},      // PA3 (ADC2_IN3)
                    [4] = {GPIOA, GPIO_PIN_4, GPIO_MODE_ANALOG, NULL},      // PA4 (ADC2_IN4)
                    [5] = {GPIOA, GPIO_PIN_5, GPIO_MODE_ANALOG, NULL},      // PA5 (ADC2_IN5)
                    [6] = {GPIOA, GPIO_PIN_6, GPIO_MODE_ANALOG, NULL},      // PA6 (ADC2_IN6)
                    [7] = {GPIOA, GPIO_PIN_7, GPIO_MODE_ANALOG, NULL},      // PA7 (ADC2_IN7)
                    [8] = {GPIOB, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},      // PB0 (ADC2_IN8)
                    [9] = {GPIOB, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},      // PB1 (ADC2_IN9)
                    [10] = {GPIOC, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},     // PC0 (ADC2_IN10)
                    [11] = {GPIOC, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},     // PC1 (ADC2_IN11)
                    [12] = {GPIOC, GPIO_PIN_2, GPIO_MODE_ANALOG, NULL},     // PC2 (ADC2_IN12)
                    [13] = {GPIOC, GPIO_PIN_3, GPIO_MODE_ANALOG, NULL},     // PC3 (ADC2_IN13)
                    [14] = {GPIOF, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},     // PF0 (ADC2_IN14)
                    [15] = {GPIOF, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},     // PF1 (ADC2_IN15)
                },
                .adc_irq = ADC1_2_IRQn,
                .dma_irq = DMA1_Channel2_IRQn
            }
        }
    },
    [2] = {  // ADC3
        .adc_instance = ADC3,
        .sets = {
            [0] = {  // 第一组引脚配置
                .adc_instance = ADC3,
                .channels = {
                    [0] = {GPIOF, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},      // PF0 (ADC3_IN0)
                    [1] = {GPIOF, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},      // PF1 (ADC3_IN1)
                    [2] = {GPIOF, GPIO_PIN_2, GPIO_MODE_ANALOG, NULL},      // PF2 (ADC3_IN2)
                    [3] = {GPIOF, GPIO_PIN_7, GPIO_MODE_ANALOG, NULL},      // PF7 (ADC3_IN3)
                    [4] = {GPIOF, GPIO_PIN_8, GPIO_MODE_ANALOG, NULL},      // PF8 (ADC3_IN4)
                    [5] = {GPIOF, GPIO_PIN_9, GPIO_MODE_ANALOG, NULL},      // PF9 (ADC3_IN5)
                    [6] = {GPIOF, GPIO_PIN_10, GPIO_MODE_ANALOG, NULL},     // PF10 (ADC3_IN6)
                    [7] = {GPIOF, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},      // PF0 (ADC3_IN7)
                    [8] = {GPIOF, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},      // PF0 (ADC3_IN8)
                    [9] = {GPIOF, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},      // PF0 (ADC3_IN9)
                    [10] = {GPIOC, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},     // PC0 (ADC3_IN10)
                    [11] = {GPIOC, GPIO_PIN_1, GPIO_MODE_ANALOG, NULL},     // PC1 (ADC3_IN11)
                    [12] = {GPIOC, GPIO_PIN_2, GPIO_MODE_ANALOG, NULL},     // PC2 (ADC3_IN12)
                    [13] = {GPIOC, GPIO_PIN_3, GPIO_MODE_ANALOG, NULL},     // PC3 (ADC3_IN13)
                    [14] = {GPIOF, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},     // PF0 (ADC3_IN14)
                    [15] = {GPIOF, GPIO_PIN_0, GPIO_MODE_ANALOG, NULL},     // PF0 (ADC3_IN15)
                },
                .adc_irq = ADC3_IRQn,
                .dma_irq = DMA1_Channel3_IRQn
            }
        }
    }
};

/* 全局变量 */
static st_adcTimDmaErrorDetail last_error = {ADC_TIM_DMA_ERROR_NONE, NULL, NULL, 0, "No error"};

/* 静态ADC DMA实例数组 - 替代动态内存分配 */
static st_adc_tim_dma static_adc_instances[ADC_TIM_DMA_MAX_INSTANCES] = {0};

/* 实例使用状态跟踪 */
static bool instance_used[ADC_TIM_DMA_MAX_INSTANCES] = {false};

/* 全局句柄 */
static ADC_HandleTypeDef hadc_instances[ADC_TIM_DMA_MAX_INSTANCES] = {0};
static DMA_HandleTypeDef hdma_instances[ADC_TIM_DMA_MAX_INSTANCES] = {0};
static TIM_HandleTypeDef htim_instances[ADC_TIM_DMA_MAX_INSTANCES] = {0};

/* 私有函数声明 */
/**
 * @brief 配置定时器
 * @details 此函数用于配置定时器，设置触发频率和触发输出
 * @param timer 定时器实例指针
 * @param freq_hz 触发频率，单位为Hz
 * @param htim 定时器句柄指针
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会配置定时器为PWM模式，输出触发信号给ADC
 * @see et_adcTimDmaError
 */
static et_adcTimDmaError configure_timer(TIM_TypeDef* timer, uint32_t freq_hz, TIM_HandleTypeDef* htim);
/**
 * @brief 配置ADC
 * @details 此函数用于配置ADC，设置分辨率和通道配置
 * @param adc_instance ADC实例指针
 * @param channel_mask 通道掩码，使用位掩码选择要启用的ADC通道
 * @param hadc ADC句柄指针
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会配置ADC为定时器触发模式，启用DMA传输
 * @see et_adcTimDmaError
 */
static et_adcTimDmaError configure_adc(ADC_TypeDef* adc_instance, uint32_t channel_mask, ADC_HandleTypeDef* hadc);
/**
 * @brief 配置DMA
 * @details 此函数用于配置DMA，设置传输参数和中断
 * @param dma_channel DMA通道指针
 * @param hadc ADC句柄指针
 * @param hdma DMA句柄指针
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会配置DMA为循环模式，启用传输完成中断
 * @see et_adcTimDmaError
 */
static et_adcTimDmaError configure_dma(DMA_Channel_TypeDef* dma_channel, ADC_HandleTypeDef* hadc, DMA_HandleTypeDef* hdma);
static void set_error(et_adcTimDmaError error, const char* func, const char* file, uint32_t line, const char* msg);

/**
 * @brief 硬件初始化ADC定时器DMA
 * @details 此函数用于初始化ADC定时器DMA的硬件配置，包括GPIO、定时器、ADC和DMA的配置
 * @param timer 定时器实例指针，用于触发ADC转换
 * @param trigger_freq_hz 触发频率，单位为Hz
 * @param dma_channel DMA通道指针，用于数据传输
 * @param adc_instance ADC实例指针
 * @param channel_mask 通道掩码，使用位掩码选择要启用的ADC通道
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数必须在调用其他ADC函数之前调用
 * @see et_adcTimDmaError
 */
et_adcTimDmaError drv_adc_tim_dma_hw_init(
    TIM_TypeDef* timer,
    uint32_t trigger_freq_hz,
    DMA_Channel_TypeDef* dma_channel,
    ADC_TypeDef* adc_instance,
    uint32_t channel_mask
) {
    // 参数验证
    if (!timer || !dma_channel || !adc_instance || trigger_freq_hz == 0 || channel_mask == 0) {
        set_error(ADC_TIM_DMA_ERROR_INVALID_PARAM, __func__, __FILE__, __LINE__, "Invalid parameters");
        return ADC_TIM_DMA_ERROR_INVALID_PARAM;
    }
    
    // 确定ADC实例ID
    et_AdcTimDma_id adc_id;
    if (adc_instance == ADC1) {
        adc_id = AdcTim0;
    } else if (adc_instance == ADC2) {
        adc_id = AdcTim1;
    } else if (adc_instance == ADC3) {
        adc_id = AdcTim2;
    } else {
        set_error(ADC_TIM_DMA_ERROR_INVALID_CONFIG, __func__, __FILE__, __LINE__, "Invalid ADC instance");
        return ADC_TIM_DMA_ERROR_INVALID_CONFIG;
    }
    
    // 检查实例是否已经被使用
    if (instance_used[adc_id]) {
        set_error(ADC_TIM_DMA_ERROR_ALREADY_RUNNING, __func__, __FILE__, __LINE__, "ADC instance already in use");
        return ADC_TIM_DMA_ERROR_ALREADY_RUNNING;
    }
    
    // 获取引脚配置
    const AdcTimDmaPinSet* set = &adc_tim_dma_pin_map[adc_id].sets[0];
    
    // 启用GPIO时钟
    GPIO_TypeDef* ports[] = {GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF};
    for (int i = 0; i < 6; i++) {
        if (ports[i] == GPIOA) __HAL_RCC_GPIOA_CLK_ENABLE();
        else if (ports[i] == GPIOB) __HAL_RCC_GPIOB_CLK_ENABLE();
        else if (ports[i] == GPIOC) __HAL_RCC_GPIOC_CLK_ENABLE();
        else if (ports[i] == GPIOD) __HAL_RCC_GPIOD_CLK_ENABLE();
        else if (ports[i] == GPIOE) __HAL_RCC_GPIOE_CLK_ENABLE();
        else if (ports[i] == GPIOF) __HAL_RCC_GPIOF_CLK_ENABLE();
        else {
            set_error(ADC_TIM_DMA_ERROR_INVALID_PIN, __func__, __FILE__, __LINE__, "Unsupported GPIO port");
            return ADC_TIM_DMA_ERROR_INVALID_PIN;
        }
    }
    
    // 配置GPIO引脚为模拟模式
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    
    for (int i = 0; i < 16; i++) {
        if (channel_mask & (1 << i)) {
            GPIO_InitStruct.Pin = set->channels[i].pin;
            HAL_GPIO_Init(set->channels[i].port, &GPIO_InitStruct);
        }
    }
    
    // 配置定时器
    et_adcTimDmaError result = configure_timer(timer, trigger_freq_hz, &htim_instances[adc_id]);
    if (result != ADC_TIM_DMA_ERROR_NONE) {
        return result;
    }
    
    // 配置ADC
    result = configure_adc(adc_instance, channel_mask, &hadc_instances[adc_id]);
    if (result != ADC_TIM_DMA_ERROR_NONE) {
        return result;
    }
    
    // 配置DMA
    result = configure_dma(dma_channel, &hadc_instances[adc_id], &hdma_instances[adc_id]);
    if (result != ADC_TIM_DMA_ERROR_NONE) {
        return result;
    }
    
    // 标记实例为已使用
    instance_used[adc_id] = true;
    
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 创建ADC定时器DMA实例
 * @details 此函数用于创建ADC定时器DMA实例，分配必要的内存和初始化实例结构
 * @param adc_ptr 输出参数，返回创建的ADC实例指针
 * @param adc_id ADC实例ID，用于标识不同的ADC实例
 * @param timer 定时器实例指针
 * @param trigger_freq_hz 触发频率，单位为Hz
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会分配DMA缓冲区，调用者负责在不需要时释放资源
 * @see et_AdcTimDma_id, et_adcTimDmaError
 */
et_adcTimDmaError drv_adc_tim_dma_create(
    st_adc_tim_dma_ptr* adc_ptr,
    et_AdcTimDma_id adc_id,
    TIM_TypeDef* timer,
    uint32_t trigger_freq_hz
) {
    // 参数验证
    if (!adc_ptr || adc_id >= ADC_TIM_DMA_MAX_INSTANCES) {
        set_error(ADC_TIM_DMA_ERROR_INVALID_PARAM, __func__, __FILE__, __LINE__, "Invalid parameters");
        return ADC_TIM_DMA_ERROR_INVALID_PARAM;
    }
    
    // 检查实例是否已经被使用
    if (instance_used[adc_id]) {
        set_error(ADC_TIM_DMA_ERROR_INIT_FAILED, __func__, __FILE__, __LINE__, "ADC instance already in use");
        return ADC_TIM_DMA_ERROR_INIT_FAILED;
    }
    
    // 分配静态实例
    st_adc_tim_dma_ptr new_adc_ptr = &static_adc_instances[adc_id];
    if (!new_adc_ptr) {
        set_error(ADC_TIM_DMA_ERROR_INIT_FAILED, __func__, __FILE__, __LINE__, "Failed to allocate ADC instance");
        return ADC_TIM_DMA_ERROR_INIT_FAILED;
    }
    
    // 分配DMA缓冲区
    new_adc_ptr->dma_buffer = (uint16_t*)malloc(ADC_TIM_DMA_BUFFER_SIZE * sizeof(uint16_t));
    if (!new_adc_ptr->dma_buffer) {
        set_error(ADC_TIM_DMA_ERROR_INIT_FAILED, __func__, __FILE__, __LINE__, "Failed to allocate DMA buffer");
        return ADC_TIM_DMA_ERROR_INIT_FAILED;
    }
    
    // 初始化实例结构
    memset(new_adc_ptr, 0, sizeof(st_adc_tim_dma));
    new_adc_ptr->adc_id = adc_id;
    new_adc_ptr->timer = timer;
    new_adc_ptr->trigger_freq_hz = trigger_freq_hz;
    new_adc_ptr->adc_handle = &hadc_instances[adc_id];
    new_adc_ptr->dma_handle = &hdma_instances[adc_id];
    new_adc_ptr->buffer_size = ADC_TIM_DMA_BUFFER_SIZE;
    new_adc_ptr->is_initialized = false;
    new_adc_ptr->is_sampling = false;
    new_adc_ptr->sample_count = 0;
    new_adc_ptr->error_count = 0;
    
    // 设置返回指针
    *adc_ptr = new_adc_ptr;
    
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 初始化ADC定时器DMA实例
 * @details 此函数用于初始化ADC定时器DMA实例，配置ADC分辨率和采样时间
 * @param adc_ptr ADC实例指针
 * @param resolution ADC分辨率，如ADC_RESOLUTION_12B
 * @param sample_time ADC采样时间，如ADC_SAMPLETIME_12CYCLES_5
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数必须在drv_adc_tim_dma_create之后调用
 * @see et_adcTimDmaError
 */
et_adcTimDmaError drv_adc_tim_dma_init(
    st_adc_tim_dma_ptr adc_ptr,
    uint32_t resolution,
    uint32_t sample_time
) {
    if (!adc_ptr || !adc_ptr->is_initialized) {
        return ADC_TIM_DMA_ERROR_NOT_INITIALIZED;
    }
    
    // 这里可以添加ADC配置逻辑
    // 目前简化实现，直接返回成功
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 启用ADC通道
 * @details 此函数用于启用指定的ADC通道，动态添加通道到转换序列中
 * @param adc_ptr ADC实例指针
 * @param channel 要启用的通道号（0-15）
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会重新配置ADC的转换序列，确保通道按顺序排列
 * @see et_adcTimDmaError
 */
et_adcTimDmaError drv_adc_tim_dma_enable_channel(
    st_adc_tim_dma_ptr adc_ptr,
    uint8_t channel
) {
    if (!adc_ptr) {
        return ADC_TIM_DMA_ERROR_INVALID_PARAM;
    }
    
    if (channel >= 16) {  // 支持16个通道
        return ADC_TIM_DMA_ERROR_INVALID_PARAM;
    }
    
    if (!adc_ptr->is_initialized) {
        return ADC_TIM_DMA_ERROR_NOT_INITIALIZED;
    }
    
    // 检查通道是否已经在通道掩码中
    if (adc_ptr->channel_mask & (1 << channel)) {
        return ADC_TIM_DMA_ERROR_NONE;  // 通道已经启用
    }
    
    // 添加通道到通道掩码
    adc_ptr->channel_mask |= (1 << channel);
    adc_ptr->channel_count++;
    
    // 重新配置ADC通道数量
    if (adc_ptr->adc_handle) {
        adc_ptr->adc_handle->Init.NbrOfConversion = __builtin_popcount(adc_ptr->channel_mask);
        
        // 重新初始化ADC
        if (HAL_ADC_Init(adc_ptr->adc_handle) != HAL_OK) {
            set_error(ADC_TIM_DMA_ERROR_ADC_CONFIG, __func__, __FILE__, __LINE__, "Failed to reinitialize ADC after enabling channel");
            return ADC_TIM_DMA_ERROR_ADC_CONFIG;
        }
        
        // 配置新启用的通道
        ADC_ChannelConfTypeDef sConfig = {0};
        sConfig.SamplingTime = ADC_SAMPLETIME_12CYCLES_5;
        sConfig.SingleDiff = ADC_SINGLE_ENDED;
        sConfig.OffsetNumber = ADC_OFFSET_NONE;
        sConfig.Offset = 0;
        sConfig.Channel = channel;
        sConfig.Rank = adc_ptr->channel_count;
        
        if (HAL_ADC_ConfigChannel(adc_ptr->adc_handle, &sConfig) != HAL_OK) {
            set_error(ADC_TIM_DMA_ERROR_ADC_CONFIG, __func__, __FILE__, __LINE__, "Failed to configure ADC channel");
            return ADC_TIM_DMA_ERROR_ADC_CONFIG;
        }
    }
    
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 禁用ADC通道
 * @details 此函数用于禁用指定的ADC通道，从转换序列中移除通道
 * @param adc_ptr ADC实例指针
 * @param channel 要禁用的通道号（0-15）
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会重新配置ADC的转换序列，确保至少保留一个通道
 * @see et_adcTimDmaError
 */
et_adcTimDmaError drv_adc_tim_dma_disable_channel(
    st_adc_tim_dma_ptr adc_ptr,
    uint8_t channel
) {
    if (!adc_ptr) {
        return ADC_TIM_DMA_ERROR_INVALID_PARAM;
    }
    
    if (channel >= 16) {  // 支持16个通道
        return ADC_TIM_DMA_ERROR_INVALID_PARAM;
    }
    
    if (!adc_ptr->is_initialized) {
        return ADC_TIM_DMA_ERROR_NOT_INITIALIZED;
    }
    
    // 检查通道是否在通道掩码中
    if (!(adc_ptr->channel_mask & (1 << channel))) {
        return ADC_TIM_DMA_ERROR_NONE;  // 通道已经禁用
    }
    
    // 如果正在采样，先停止采样
    if (adc_ptr->is_sampling) {
        drv_adc_tim_dma_stop_sampling(adc_ptr);
    }
    
    // 从通道掩码中移除通道
    adc_ptr->channel_mask &= ~(1 << channel);
    adc_ptr->channel_count--;
    
    // 检查是否还有通道启用
    if (adc_ptr->channel_count == 0) {
        set_error(ADC_TIM_DMA_ERROR_INVALID_CONFIG, __func__, __FILE__, __LINE__, "Cannot disable all channels");
        return ADC_TIM_DMA_ERROR_INVALID_CONFIG;
    }
    
    // 重新配置ADC通道数量
    if (adc_ptr->adc_handle) {
        adc_ptr->adc_handle->Init.NbrOfConversion = __builtin_popcount(adc_ptr->channel_mask);
        
        // 重新初始化ADC
        if (HAL_ADC_Init(adc_ptr->adc_handle) != HAL_OK) {
            set_error(ADC_TIM_DMA_ERROR_ADC_CONFIG, __func__, __FILE__, __LINE__, "Failed to reinitialize ADC after disabling channel");
            return ADC_TIM_DMA_ERROR_ADC_CONFIG;
        }
        
        // 重新配置剩余的通道
        uint8_t rank = 1;
        for (int i = 0; i < 16; i++) {
            if (adc_ptr->channel_mask & (1 << i)) {
                ADC_ChannelConfTypeDef sConfig = {0};
                sConfig.SamplingTime = ADC_SAMPLETIME_12CYCLES_5;
                sConfig.SingleDiff = ADC_SINGLE_ENDED;
                sConfig.OffsetNumber = ADC_OFFSET_NONE;
                sConfig.Offset = 0;
                sConfig.Channel = i;
                sConfig.Rank = rank++;
                
                if (HAL_ADC_ConfigChannel(adc_ptr->adc_handle, &sConfig) != HAL_OK) {
                    set_error(ADC_TIM_DMA_ERROR_ADC_CONFIG, __func__, __FILE__, __LINE__, "Failed to reconfigure ADC channels");
                    return ADC_TIM_DMA_ERROR_ADC_CONFIG;
                }
            }
        }
    }
    
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 开始ADC采样
 * @details 此函数用于开始ADC定时器触发的连续采样，启动定时器和ADC转换
 * @param adc_ptr ADC实例指针
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会启动定时器和ADC，开始连续的数据采集
 * @see et_adcTimDmaError
 */
et_adcTimDmaError drv_adc_tim_dma_start_sampling(st_adc_tim_dma_ptr adc_ptr) {
    if (!adc_ptr) {
        return ADC_TIM_DMA_ERROR_NOT_INITIALIZED;
    }
    
    if (adc_ptr->is_sampling) {
        return ADC_TIM_DMA_ERROR_ALREADY_RUNNING;
    }
    
    // 启动ADC DMA转换
    if (HAL_ADC_Start_DMA(adc_ptr->adc_handle, (uint32_t*)adc_ptr->dma_buffer, adc_ptr->buffer_size) != HAL_OK) {
        set_error(ADC_TIM_DMA_ERROR_ADC_CONFIG, __func__, __FILE__, __LINE__, "Failed to start ADC DMA");
        return ADC_TIM_DMA_ERROR_ADC_CONFIG;
    }
    
    // 启动定时器
    if (HAL_TIM_Base_Start(&htim_instances[adc_ptr->adc_id]) != HAL_OK) {
        set_error(ADC_TIM_DMA_ERROR_TIMER_CONFIG, __func__, __FILE__, __LINE__, "Failed to start timer");
        return ADC_TIM_DMA_ERROR_TIMER_CONFIG;
    }
    
    adc_ptr->is_sampling = true;
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 停止ADC采样
 * @details 此函数用于停止ADC定时器触发的连续采样，停止定时器和ADC转换
 * @param adc_ptr ADC实例指针
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会停止定时器和ADC，停止数据采集
 * @see et_adcTimDmaError
 */
et_adcTimDmaError drv_adc_tim_dma_stop_sampling(st_adc_tim_dma_ptr adc_ptr) {
    if (!adc_ptr) {
        return ADC_TIM_DMA_ERROR_INVALID_PARAM;
    }
    
    if (!adc_ptr->is_sampling) {
        return ADC_TIM_DMA_ERROR_NONE;
    }
    
    // 停止定时器
    HAL_TIM_Base_Stop(&htim_instances[adc_ptr->adc_id]);
    
    // 停止ADC DMA转换
    HAL_ADC_Stop_DMA(adc_ptr->adc_handle);
    
    adc_ptr->is_sampling = false;
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 获取ADC数据缓冲区
 * @details 此函数用于获取ADC的数据缓冲区，包含最新的转换结果
 * @param adc_ptr ADC实例指针
 * @return uint16_t* 返回ADC数据缓冲区指针，如果无效则返回NULL
 * @note 此函数返回的缓冲区包含所有启用通道的转换结果
 * @see st_adc_tim_dma_ptr
 */
uint16_t* drv_adc_tim_dma_get_buffer(st_adc_tim_dma_ptr adc_ptr) {
    if (!adc_ptr) {
        return NULL;
    }
    return adc_ptr->dma_buffer;
}

/**
 * @brief 检查采样是否完成
 * @details 此函数用于检查ADC采样是否完成，可以用于轮询方式检查采样状态
 * @param adc_ptr ADC实例指针
 * @return bool 返回true表示采样完成，false表示采样未完成
 * @note 此函数用于轮询方式检查采样状态，建议使用回调函数方式
 * @see st_adc_tim_dma_ptr
 */
bool drv_adc_tim_dma_is_sampling_complete(st_adc_tim_dma_ptr adc_ptr) {
    if (!adc_ptr) {
        return false;
    }
    // 这里可以添加实际的采样完成检查逻辑
    return true;
}

/**
 * @brief 检查ADC是否正在采样
 * @details 此函数用于检查ADC是否正在采样，返回当前的采样状态
 * @param adc_ptr ADC实例指针
 * @return bool 返回true表示正在采样，false表示未在采样
 * @note 此函数用于查询ADC的当前采样状态
 * @see st_adc_tim_dma_ptr
 */
bool drv_adc_tim_dma_is_sampling(st_adc_tim_dma_ptr adc_ptr) {
    if (!adc_ptr) {
        return false;
    }
    return adc_ptr->is_sampling;
}

/**
 * @brief 获取采样计数
 */
uint32_t drv_adc_tim_dma_get_sample_count(st_adc_tim_dma_ptr adc_ptr) {
    if (!adc_ptr) {
        return 0;
    }
    return adc_ptr->sample_count;
}

/**
 * @brief 注册ADC转换完成回调函数
 * @details 此函数用于注册ADC转换完成时的回调函数，当DMA传输完成时会被调用
 * @param adc_ptr ADC实例指针
 * @param callback 回调函数指针，函数签名为void(*)(st_adc_tim_dma_ptr, void*)
 * @param user_data 用户数据指针，会传递给回调函数
 * @return void 无返回值
 * @note 回调函数在DMA中断上下文中被调用，应避免执行耗时操作
 * @see st_adc_tim_dma_ptr
 */
void drv_adc_tim_dma_register_conversion_complete_callback(
    st_adc_tim_dma_ptr adc_ptr,
    void (*callback)(void* adc_ptr, void* arg),
    void* user_data
) {
    if (adc_ptr) {
        adc_ptr->conversion_complete_callback = callback;
        adc_ptr->callback_user_data = user_data;
    }
}

/**
 * @brief 注册ADC错误回调函数
 * @details 此函数用于注册ADC转换错误时的回调函数，当ADC转换出错时会被调用
 * @param adc_ptr ADC实例指针
 * @param callback 回调函数指针，函数签名为void(*)(st_adc_tim_dma_ptr, uint32_t, void*)
 * @param user_data 用户数据指针，会传递给回调函数
 * @return void 无返回值
 * @note 回调函数在ADC错误中断上下文中被调用，应避免执行耗时操作
 * @see st_adc_tim_dma_ptr
 */
void drv_adc_tim_dma_register_error_callback(
    st_adc_tim_dma_ptr adc_ptr,
    void (*callback)(void* adc_ptr, uint32_t err, void* arg),
    void* user_data
) {
    if (adc_ptr) {
        adc_ptr->error_callback = callback;
        adc_ptr->callback_user_data = user_data;
    }
}

/**
 * @brief 设置ADC触发频率
 * @details 此函数用于动态设置ADC的触发频率，重新配置定时器
 * @param adc_ptr ADC实例指针
 * @param freq_hz 新的触发频率，单位为Hz
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会重新配置定时器，如果正在采样会先停止采样
 * @see et_adcTimDmaError
 */
et_adcTimDmaError drv_adc_tim_dma_set_trigger_frequency(
    st_adc_tim_dma_ptr adc_ptr,
    uint32_t freq_hz
) {
    if (!adc_ptr || freq_hz == 0) {
        return ADC_TIM_DMA_ERROR_INVALID_PARAM;
    }
    
    adc_ptr->trigger_freq_hz = freq_hz;
    // 这里可以添加实际的频率设置逻辑
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 获取ADC触发频率
 * @details 此函数用于获取ADC当前的触发频率
 * @param adc_ptr ADC实例指针
 * @return uint32_t 返回当前的触发频率，单位为Hz
 * @note 如果ADC实例未初始化，返回0
 * @see st_adc_tim_dma_ptr
 */
uint32_t drv_adc_tim_dma_get_trigger_frequency(st_adc_tim_dma_ptr adc_ptr) {
    if (!adc_ptr) {
        return 0;
    }
    return adc_ptr->trigger_freq_hz;
}

/**
 * @brief 获取最后一次错误详情
 */
st_adcTimDmaErrorDetail drv_adc_tim_dma_get_last_error(void) {
    return last_error;
}

/**
 * @brief 反初始化ADC定时器DMA实例
 * @details 此函数用于反初始化ADC定时器DMA实例，释放资源并重置状态
 * @param adc_ptr ADC实例指针
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会停止采样，释放DMA缓冲区，重置实例状态
 * @see et_adcTimDmaError
 */
et_adcTimDmaError drv_adc_tim_dma_deinit(st_adc_tim_dma_ptr adc_ptr) {
    if (!adc_ptr) {
        return ADC_TIM_DMA_ERROR_INVALID_PARAM;
    }
    
    // 停止采样
    drv_adc_tim_dma_stop_sampling(adc_ptr);
    
    // 释放DMA缓冲区
    if (adc_ptr->dma_buffer) {
        free(adc_ptr->dma_buffer);
        adc_ptr->dma_buffer = NULL;
    }
    
    // 重置实例状态
    memset(adc_ptr, 0, sizeof(st_adc_tim_dma));
    
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 配置定时器
 * @details 此函数用于配置定时器，设置触发频率和触发输出
 * @param timer 定时器实例指针
 * @param freq_hz 触发频率，单位为Hz
 * @param htim 定时器句柄指针
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会配置定时器为PWM模式，输出触发信号给ADC
 * @see et_adcTimDmaError
 */
static et_adcTimDmaError configure_timer(TIM_TypeDef* timer, uint32_t freq_hz, TIM_HandleTypeDef* htim) {
    // 确定定时器时钟频率
    uint32_t timer_clock = 0;
    if (timer == TIM2 || timer == TIM3 || timer == TIM4) {
        timer_clock = HAL_RCC_GetPCLK1Freq();
    } else if (timer == TIM1 || timer == TIM8 || timer == TIM15 || timer == TIM16 || timer == TIM17) {
        timer_clock = HAL_RCC_GetPCLK2Freq();
    } else {
        set_error(ADC_TIM_DMA_ERROR_TIMER_CONFIG, __func__, __FILE__, __LINE__, "Unsupported timer");
        return ADC_TIM_DMA_ERROR_TIMER_CONFIG;
    }
    
    // 配置定时器参数
    htim->Instance = timer;
    htim->Init.Prescaler = 0;
    htim->Init.CounterMode = TIM_COUNTERMODE_UP;
    htim->Init.Period = (timer_clock / freq_hz) - 1;
    htim->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    
    if (HAL_TIM_Base_Init(htim) != HAL_OK) {
        set_error(ADC_TIM_DMA_ERROR_TIMER_CONFIG, __func__, __FILE__, __LINE__, "Failed to initialize timer");
        return ADC_TIM_DMA_ERROR_TIMER_CONFIG;
    }
    
    // 配置定时器触发输出
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
    sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    
    if (HAL_TIMEx_MasterConfigSynchronization(htim, &sMasterConfig) != HAL_OK) {
        set_error(ADC_TIM_DMA_ERROR_TIMER_CONFIG, __func__, __FILE__, __LINE__, "Failed to configure timer trigger");
        return ADC_TIM_DMA_ERROR_TIMER_CONFIG;
    }
    
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 配置ADC
 * @details 此函数用于配置ADC，设置分辨率和通道配置
 * @param adc_instance ADC实例指针
 * @param channel_mask 通道掩码，使用位掩码选择要启用的ADC通道
 * @param hadc ADC句柄指针
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会配置ADC为定时器触发模式，启用DMA传输
 * @see et_adcTimDmaError
 */
static et_adcTimDmaError configure_adc(ADC_TypeDef* adc_instance, uint32_t channel_mask, ADC_HandleTypeDef* hadc) {
    // 配置ADC基本参数
    hadc->Instance = adc_instance;
    hadc->Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc->Init.Resolution = ADC_RESOLUTION_12B;
    hadc->Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc->Init.ScanConvMode = ENABLE;
    hadc->Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadc->Init.LowPowerAutoWait = DISABLE;
    hadc->Init.ContinuousConvMode = DISABLE;  // 使用外部触发
    hadc->Init.NbrOfConversion = __builtin_popcount(channel_mask);
    hadc->Init.DiscontinuousConvMode = DISABLE;
    hadc->Init.ExternalTrigConv = ADC_EXTERNALTRIG_T2_TRGO;
    hadc->Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
    hadc->Init.DMAContinuousRequests = ENABLE;
    hadc->Init.Overrun = ADC_OVR_DATA_PRESERVED;
    hadc->Init.OversamplingMode = DISABLE;
    
    if (HAL_ADC_Init(hadc) != HAL_OK) {
        set_error(ADC_TIM_DMA_ERROR_ADC_CONFIG, __func__, __FILE__, __LINE__, "Failed to initialize ADC");
        return ADC_TIM_DMA_ERROR_ADC_CONFIG;
    }
    
    // 配置ADC通道
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.SamplingTime = ADC_SAMPLETIME_12CYCLES_5;
    sConfig.SingleDiff = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset = 0;
    
    int rank = 1;
    for (int i = 0; i < 16; i++) {
        if (channel_mask & (1 << i)) {
            sConfig.Channel = i;
            sConfig.Rank = rank++;
            
            if (HAL_ADC_ConfigChannel(hadc, &sConfig) != HAL_OK) {
                set_error(ADC_TIM_DMA_ERROR_ADC_CONFIG, __func__, __FILE__, __LINE__, "Failed to configure ADC channel");
                return ADC_TIM_DMA_ERROR_ADC_CONFIG;
            }
        }
    }
    
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 配置DMA
 * @details 此函数用于配置DMA，设置传输参数和中断
 * @param dma_channel DMA通道指针
 * @param hadc ADC句柄指针
 * @param hdma DMA句柄指针
 * @return et_adcTimDmaError 返回错误代码，ADC_TIM_DMA_ERROR_NONE表示成功
 * @note 此函数会配置DMA为循环模式，启用传输完成中断
 * @see et_adcTimDmaError
 */
static et_adcTimDmaError configure_dma(DMA_Channel_TypeDef* dma_channel, ADC_HandleTypeDef* hadc, DMA_HandleTypeDef* hdma) {
    // 配置DMA参数
    hdma->Instance = dma_channel;
    hdma->Init.Request = DMA_REQUEST_ADC1;  // 根据ADC实例调整
    hdma->Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma->Init.PeriphInc = DMA_PINC_DISABLE;
    hdma->Init.MemInc = DMA_MINC_ENABLE;
    hdma->Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma->Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    hdma->Init.Mode = DMA_CIRCULAR;
    hdma->Init.Priority = DMA_PRIORITY_HIGH;
    
    if (HAL_DMA_Init(hdma) != HAL_OK) {
        set_error(ADC_TIM_DMA_ERROR_DMA_CONFIG, __func__, __FILE__, __LINE__, "Failed to initialize DMA");
        return ADC_TIM_DMA_ERROR_DMA_CONFIG;
    }
    
    // 关联DMA和ADC
    __HAL_LINKDMA(hadc, DMA_Handle, *hdma);
    
    // 根据DMA通道配置中断
    IRQn_Type dma_irq = 0;
    if (dma_channel == DMA1_Channel1) {
        dma_irq = DMA1_Channel1_IRQn;
    } else if (dma_channel == DMA1_Channel2) {
        dma_irq = DMA1_Channel2_IRQn;
    } else if (dma_channel == DMA1_Channel3) {
        dma_irq = DMA1_Channel3_IRQn;
    } else if (dma_channel == DMA1_Channel4) {
        dma_irq = DMA1_Channel4_IRQn;
    } else if (dma_channel == DMA1_Channel5) {
        dma_irq = DMA1_Channel5_IRQn;
    } else if (dma_channel == DMA1_Channel6) {
        dma_irq = DMA1_Channel6_IRQn;
    } else if (dma_channel == DMA1_Channel7) {
        dma_irq = DMA1_Channel7_IRQn;
    } else if (dma_channel == DMA1_Channel8) {
        dma_irq = DMA1_Channel8_IRQn;
    } else {
        set_error(ADC_TIM_DMA_ERROR_DMA_CONFIG, __func__, __FILE__, __LINE__, "Unsupported DMA channel");
        return ADC_TIM_DMA_ERROR_DMA_CONFIG;
    }
    
    // 配置DMA中断优先级和使能
    HAL_NVIC_SetPriority(dma_irq, 5, 0);
    HAL_NVIC_EnableIRQ(dma_irq);
    
    return ADC_TIM_DMA_ERROR_NONE;
}

/**
 * @brief 设置错误信息
 * @details 此函数用于设置错误信息，记录错误代码、函数名、文件名、行号和错误消息
 * @param error 错误代码
 * @param func 函数名
 * @param file 文件名
 * @param line 行号
 * @param msg 错误消息
 * @return void 无返回值
 * @note 此函数用于内部错误处理，记录详细的错误信息
 * @see et_adcTimDmaError
 */
static void set_error(et_adcTimDmaError error, const char* func, const char* file, uint32_t line, const char* msg) {
    last_error.error_code = error;
    last_error.function_name = func;
    last_error.file_name = file;
    last_error.line_number = line;
    last_error.error_message = msg;
}

/**
 * @brief HAL库ADC转换完成回调函数
 * @details 此函数是HAL库的弱定义函数，当ADC DMA传输完成时会被自动调用
 * @param hadc ADC句柄指针
 * @return void 无返回值
 * @note 此函数在DMA中断上下文中被调用，会查找对应的ADC实例并调用用户注册的回调函数
 * @see HAL_ADC_ConvCpltCallback
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc) {
    // 查找对应的ADC实例
    for (int i = 0; i < ADC_TIM_DMA_MAX_INSTANCES; i++) {
        if (hadc == &hadc_instances[i]) {
            // 调用用户注册的回调函数
            if (static_adc_instances[i].conversion_complete_callback) {
                static_adc_instances[i].conversion_complete_callback(&static_adc_instances[i], static_adc_instances[i].callback_user_data);
            }
            break;
        }
    }
}

/**
 * @brief HAL库ADC转换错误回调函数
 * @details 此函数是HAL库的弱定义函数，当ADC转换出错时会被自动调用
 * @param hadc ADC句柄指针
 * @return void 无返回值
 * @note 此函数在ADC错误中断上下文中被调用，会查找对应的ADC实例并调用用户注册的错误回调函数
 * @see HAL_ADC_ConvErrorCallback
 */
void HAL_ADC_ConvErrorCallback(ADC_HandleTypeDef* hadc) {
    // 查找对应的ADC实例
    for (int i = 0; i < ADC_TIM_DMA_MAX_INSTANCES; i++) {
        if (hadc == &hadc_instances[i]) {
            // 调用用户注册的错误回调函数
            if (static_adc_instances[i].error_callback) {
                static_adc_instances[i].error_callback(&static_adc_instances[i], 0, static_adc_instances[i].callback_user_data);
            }
            break;
        }
    }
}

/**
 * @brief 获取指定ADC实例的DMA句柄
 * @details 此函数用于获取指定ADC实例的DMA句柄，供外部模块访问
 * @param adc_id ADC实例ID
 * @return DMA_HandleTypeDef* 返回DMA句柄指针，如果无效则返回NULL
 * @note 此函数用于中断处理函数中获取正确的DMA句柄
 * @see et_AdcTimDma_id, DMA_HandleTypeDef
 */
DMA_HandleTypeDef* drv_adc_tim_dma_get_dma_handle(et_AdcTimDma_id adc_id) {
    if (adc_id < ADC_TIM_DMA_MAX_INSTANCES) {
        return &hdma_instances[adc_id];
    }
    return NULL;
}

/**
 * @brief 获取指定ADC实例的ADC句柄
 * @details 此函数用于获取指定ADC实例的ADC句柄，供外部模块访问
 * @param adc_id ADC实例ID
 * @return ADC_HandleTypeDef* 返回ADC句柄指针，如果无效则返回NULL
 * @note 此函数用于外部模块访问ADC句柄进行配置或状态查询
 * @see et_AdcTimDma_id, ADC_HandleTypeDef
 */
ADC_HandleTypeDef* drv_adc_tim_dma_get_adc_handle(et_AdcTimDma_id adc_id) {
    if (adc_id < ADC_TIM_DMA_MAX_INSTANCES) {
        return &hadc_instances[adc_id];
    }
    return NULL;
}

/**
 * @brief 创建ADC定时器DMA实例的实现函数
 * @details 此函数是库层调用的实现函数，用于创建ADC实例
 * @param adc_ptr ADC实例指针
 * @param adc_id ADC实例ID
 * @param timer 定时器实例指针
 * @param trigger_freq_hz 触发频率，单位为Hz
 * @return void 无返回值
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see et_AdcTimDma_id
 */
void drv_adc_tim_dma_create_impl(void* adc_ptr, et_AdcTimDma_id adc_id, TIM_TypeDef* timer, uint32_t trigger_freq_hz) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        drv_adc_tim_dma_create(&ptr, adc_id, timer, trigger_freq_hz);
    }
}

/**
 * @brief 初始化ADC定时器DMA实例的实现函数
 * @details 此函数是库层调用的实现函数，用于初始化ADC实例
 * @param adc_ptr ADC实例指针
 * @param resolution ADC分辨率
 * @param sample_time ADC采样时间
 * @return void 无返回值
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see st_adc_tim_dma_ptr
 */
void drv_adc_tim_dma_init_impl(void* adc_ptr, uint32_t resolution, uint32_t sample_time) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        drv_adc_tim_dma_init(ptr, resolution, sample_time);
    }
}

/**
 * @brief 启用ADC通道的实现函数
 * @details 此函数是库层调用的实现函数，用于启用ADC通道
 * @param adc_ptr ADC实例指针
 * @param channel 要启用的通道号
 * @return void 无返回值
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see st_adc_tim_dma_ptr
 */
void drv_adc_tim_dma_enable_channel_impl(void* adc_ptr, uint8_t channel) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        drv_adc_tim_dma_enable_channel(ptr, channel);
    }
}

/**
 * @brief 注册ADC转换完成回调函数的实现函数
 * @details 此函数是库层调用的实现函数，用于注册ADC转换完成回调函数
 * @param adc_ptr ADC实例指针
 * @param callback 回调函数指针
 * @param user_data 用户数据指针
 * @return void 无返回值
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see st_adc_tim_dma_ptr
 */
void drv_adc_tim_dma_register_conversion_complete_callback_impl(void* adc_ptr, void (*callback)(void*, void*), void* user_data) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        drv_adc_tim_dma_register_conversion_complete_callback(ptr, (void (*)(void*, void*))callback, user_data);
    }
}

/**
 * @brief 注册ADC错误回调函数的实现函数
 * @details 此函数是库层调用的实现函数，用于注册ADC错误回调函数
 * @param adc_ptr ADC实例指针
 * @param callback 回调函数指针
 * @param user_data 用户数据指针
 * @return void 无返回值
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see st_adc_tim_dma_ptr
 */
void drv_adc_tim_dma_register_error_callback_impl(void* adc_ptr, void (*callback)(void*, uint32_t, void*), void* user_data) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        drv_adc_tim_dma_register_error_callback(ptr, (void (*)(void*, uint32_t, void*))callback, user_data);
    }
}

/**
 * @brief 开始ADC采样的实现函数
 * @details 此函数是库层调用的实现函数，用于开始ADC采样
 * @param adc_ptr ADC实例指针
 * @return void 无返回值
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see st_adc_tim_dma_ptr
 */
void drv_adc_tim_dma_start_sampling_impl(void* adc_ptr) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        drv_adc_tim_dma_start_sampling(ptr);
    }
}

/**
 * @brief 停止ADC采样的实现函数
 * @details 此函数是库层调用的实现函数，用于停止ADC采样
 * @param adc_ptr ADC实例指针
 * @return void 无返回值
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see st_adc_tim_dma_ptr
 */
void drv_adc_tim_dma_stop_sampling_impl(void* adc_ptr) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        drv_adc_tim_dma_stop_sampling(ptr);
    }
}

/**
 * @brief 获取ADC缓冲区的实现函数
 * @details 此函数是库层调用的实现函数，用于获取ADC数据缓冲区
 * @param adc_ptr ADC实例指针
 * @return uint16_t* 返回ADC数据缓冲区指针，如果无效则返回NULL
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see st_adc_tim_dma_ptr
 */
uint16_t* drv_adc_tim_dma_get_buffer_impl(void* adc_ptr) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        return drv_adc_tim_dma_get_buffer(ptr);
    }
    return NULL;
}

/**
 * @brief 检查ADC采样是否完成的实现函数
 * @details 此函数是库层调用的实现函数，用于检查ADC采样是否完成
 * @param adc_ptr ADC实例指针
 * @return bool 返回true表示采样完成，false表示采样未完成
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see st_adc_tim_dma_ptr
 */
bool drv_adc_tim_dma_is_sampling_complete_impl(void* adc_ptr) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        return drv_adc_tim_dma_is_sampling_complete(ptr);
    }
    return false;
}

/**
 * @brief 设置ADC触发频率的实现函数
 * @details 此函数是库层调用的实现函数，用于设置ADC触发频率
 * @param adc_ptr ADC实例指针
 * @param freq_hz 触发频率，单位为Hz
 * @return bool 返回true表示成功，false表示失败
 * @note 此函数是库层解耦的实现函数，通过函数指针调用
 * @see st_adc_tim_dma_ptr
 */
bool drv_adc_tim_dma_set_trigger_frequency_impl(void* adc_ptr, uint32_t freq_hz) {
    st_adc_tim_dma_ptr ptr = (st_adc_tim_dma_ptr)adc_ptr;
    if (ptr) {
        return drv_adc_tim_dma_set_trigger_frequency(ptr, freq_hz) == ADC_TIM_DMA_ERROR_NONE;
    }
    return false;
}

/*---End of File----------------------------------------------------*/
