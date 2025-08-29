/**
  ******************************************************************************
  * @file:    drv_encoder.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 编码器驱动层实现文件
  ******************************************************************************
  */

#include "drv_encoder.h"

// 全局定时器句柄定义
static TIM_HandleTypeDef htim_encoder[EncoderSum];

// 全局错误详情
static st_encoderErrorDetail last_error = {ENCODER_ERROR_NONE, NULL, 0, NULL};

// 编码器引脚映射表
static const EncoderPinMap encoder_pin_map[] = {
    [0] = {
        .tim_instance = TIM1,
        .sets = {
            [0] = {
                .tim_instance = TIM1,
                .ch1 = {GPIOA, GPIO_PIN_8,  GPIO_AF2_TIM1},
                .ch2 = {GPIOA, GPIO_PIN_9,  GPIO_AF2_TIM1},
                .irq = TIM1_UP_TIM16_IRQn
            },
            [1] = {
                .tim_instance = TIM1,
                .ch1 = {GPIOE, GPIO_PIN_9,  GPIO_AF2_TIM1},
                .ch2 = {GPIOE, GPIO_PIN_11, GPIO_AF2_TIM1},
                .irq = TIM1_UP_TIM16_IRQn
            }
        }
    },
    [1] = {
        .tim_instance = TIM2,
        .sets = {
            [0] = {
                .tim_instance = TIM2,
                .ch1 = {GPIOA, GPIO_PIN_0,  GPIO_AF2_TIM2},
                .ch2 = {GPIOA, GPIO_PIN_1,  GPIO_AF2_TIM2},
                .irq = TIM2_IRQn
            },
            [1] = {
                .tim_instance = TIM2,
                .ch1 = {GPIOA, GPIO_PIN_5,  GPIO_AF2_TIM2},
                .ch2 = {GPIOB, GPIO_PIN_3,  GPIO_AF2_TIM2},
                .irq = TIM2_IRQn
            },
            [2] = {
                .tim_instance = TIM2,
                .ch1 = {GPIOA, GPIO_PIN_15, GPIO_AF2_TIM2},
                .ch2 = {GPIOD, GPIO_PIN_4,  GPIO_AF2_TIM2},
                .irq = TIM2_IRQn
            },
            [3] = {
                .tim_instance = TIM2,
                .ch1 = {GPIOD, GPIO_PIN_3,  GPIO_AF2_TIM2},
                .ch2 = {GPIOD, GPIO_PIN_4,  GPIO_AF2_TIM2},
                .irq = TIM2_IRQn
            }
        }
    },
    [2] = {
        .tim_instance = TIM3,
        .sets = {
            [0] = {
                .tim_instance = TIM3,
                .ch1 = {GPIOA, GPIO_PIN_6,  GPIO_AF2_TIM3},
                .ch2 = {GPIOA, GPIO_PIN_7,  GPIO_AF2_TIM3},
                .irq = TIM3_IRQn
            },
            [1] = {
                .tim_instance = TIM3,
                .ch1 = {GPIOB, GPIO_PIN_4,  GPIO_AF2_TIM3},
                .ch2 = {GPIOB, GPIO_PIN_5,  GPIO_AF2_TIM3},
                .irq = TIM3_IRQn
            },
            [2] = {
                .tim_instance = TIM3,
                .ch1 = {GPIOC, GPIO_PIN_6,  GPIO_AF2_TIM3},
                .ch2 = {GPIOC, GPIO_PIN_7,  GPIO_AF2_TIM3},
                .irq = TIM3_IRQn
            },
            [3] = {
                .tim_instance = TIM3,
                .ch1 = {GPIOE, GPIO_PIN_3,  GPIO_AF2_TIM3},
                .ch2 = {GPIOE, GPIO_PIN_4,  GPIO_AF2_TIM3},
                .irq = TIM3_IRQn
            }
        }
    },
    [3] = {
        .tim_instance = TIM4,
        .sets = {
            [0] = {
                .tim_instance = TIM4,
                .ch1 = {GPIOB, GPIO_PIN_6,  GPIO_AF2_TIM4},
                .ch2 = {GPIOB, GPIO_PIN_7,  GPIO_AF2_TIM4},
                .irq = TIM4_IRQn
            },
            [1] = {
                .tim_instance = TIM4,
                .ch1 = {GPIOD, GPIO_PIN_12, GPIO_AF2_TIM4},
                .ch2 = {GPIOD, GPIO_PIN_13, GPIO_AF2_TIM4},
                .irq = TIM4_IRQn
            }
        }
    },
    [4] = {
        .tim_instance = TIM5,
        .sets = {
            [0] = {
                .tim_instance = TIM5,
                .ch1 = {GPIOA, GPIO_PIN_0,  GPIO_AF2_TIM5},
                .ch2 = {GPIOA, GPIO_PIN_1,  GPIO_AF2_TIM5},
                .irq = TIM5_IRQn
            }
        }
    },
    [5] = {
        .tim_instance = TIM8,
        .sets = {
            [0] = {
                .tim_instance = TIM8,
                .ch1 = {GPIOC, GPIO_PIN_6,  GPIO_AF3_TIM8},
                .ch2 = {GPIOC, GPIO_PIN_7,  GPIO_AF3_TIM8},
                .irq = TIM8_UP_IRQn
            }
        }
    },
    [6] = {
        .tim_instance = TIM20,
        .sets = {
            [0] = {
                .tim_instance = TIM20,
                .ch1 = {GPIOE, GPIO_PIN_2,  GPIO_AF3_TIM20},
                .ch2 = {GPIOE, GPIO_PIN_3,  GPIO_AF3_TIM20},
                .irq = TIM20_UP_IRQn
            },
            [1] = {
                .tim_instance = TIM20,
                .ch1 = {GPIOF, GPIO_PIN_12, GPIO_AF3_TIM20},
                .ch2 = {GPIOF, GPIO_PIN_13, GPIO_AF3_TIM20},
                .irq = TIM20_UP_IRQn
            }
        }
    }
};

// 私有函数声明
static void drv_encoder_get_value_impl(st_encoder_ptr ptr);
static void drv_encoder_get_speed_impl(st_encoder_ptr ptr);
static et_EncoderDirection drv_encoder_get_direction_impl(st_encoder_ptr ptr);
static et_EncoderState drv_encoder_get_state_impl(st_encoder_ptr ptr);
static int drv_encoder_start_impl(st_encoder_ptr ptr, uint32_t channel);
static int drv_encoder_stop_impl(st_encoder_ptr ptr, uint32_t channel);
static void drv_encoder_reset_impl(st_encoder_ptr ptr);
static void encoder_initialize_impl(st_encoder_ptr ptr);
static void drv_encoder_configure_impl(st_encoder_ptr ptr);
static void drv_encoder_gpio_init_by_map(const EncoderPinSet* pin_set);

/**
 * @brief 根据引脚映射表初始化GPIO
 * @param pin_set 引脚集合指针
 */
static void drv_encoder_gpio_init_by_map(const EncoderPinSet* pin_set) {
    if (pin_set == NULL) return;
    
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // 使能GPIO时钟
    if (pin_set->ch1.port == GPIOA) {
        __HAL_RCC_GPIOA_CLK_ENABLE();
    } else if (pin_set->ch1.port == GPIOB) {
        __HAL_RCC_GPIOB_CLK_ENABLE();
    } else if (pin_set->ch1.port == GPIOC) {
        __HAL_RCC_GPIOC_CLK_ENABLE();
    } else if (pin_set->ch1.port == GPIOD) {
        __HAL_RCC_GPIOD_CLK_ENABLE();
    } else if (pin_set->ch1.port == GPIOE) {
        __HAL_RCC_GPIOE_CLK_ENABLE();
    } else if (pin_set->ch1.port == GPIOF) {
        __HAL_RCC_GPIOF_CLK_ENABLE();
    } else if (pin_set->ch1.port == GPIOG) {
        __HAL_RCC_GPIOG_CLK_ENABLE();
    }
    
    // 如果CH2在不同的端口，也需要使能其时钟
    if (pin_set->ch2.port != pin_set->ch1.port) {
        if (pin_set->ch2.port == GPIOA) {
            __HAL_RCC_GPIOA_CLK_ENABLE();
        } else if (pin_set->ch2.port == GPIOB) {
            __HAL_RCC_GPIOB_CLK_ENABLE();
        } else if (pin_set->ch2.port == GPIOC) {
            __HAL_RCC_GPIOC_CLK_ENABLE();
        } else if (pin_set->ch2.port == GPIOD) {
            __HAL_RCC_GPIOD_CLK_ENABLE();
        } else if (pin_set->ch2.port == GPIOE) {
            __HAL_RCC_GPIOE_CLK_ENABLE();
        } else if (pin_set->ch2.port == GPIOF) {
            __HAL_RCC_GPIOF_CLK_ENABLE();
        } else if (pin_set->ch2.port == GPIOG) {
            __HAL_RCC_GPIOG_CLK_ENABLE();
        }
    }
    
    // 配置CH1 GPIO
    GPIO_InitStruct.Pin = pin_set->ch1.pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = pin_set->ch1.af;
    HAL_GPIO_Init(pin_set->ch1.port, &GPIO_InitStruct);
    
    // 配置CH2 GPIO
    GPIO_InitStruct.Pin = pin_set->ch2.pin;
    GPIO_InitStruct.Alternate = pin_set->ch2.af;
    HAL_GPIO_Init(pin_set->ch2.port, &GPIO_InitStruct);
}

/**
 * @brief 获取编码器值
 * @param ptr 编码器指针
 */
static void drv_encoder_get_value_impl(st_encoder_ptr ptr) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return;
    
    TIM_HandleTypeDef* htim = ptr->hw_ptr;
    
    // 读取当前计数值
    uint32_t current_count = __HAL_TIM_GET_COUNTER(htim);
    
    // 计算方向
    if (__HAL_TIM_IS_TIM_COUNTING_DOWN(htim)) {
        ptr->direction = ENCODER_DIRECTION_REVERSE;
    } else {
        ptr->direction = ENCODER_DIRECTION_FORWARD;
    }
    
    // 处理溢出
    if (current_count != ptr->last_count) {
        int32_t diff = (int32_t)current_count - (int32_t)ptr->last_count;
        
        // 处理16位定时器的溢出（TI12模式 + 双边沿检测 = 4倍分辨率）
        if (htim->Init.Period == 65535) {
            // 由于使用TI12模式和双边沿检测，分辨率提高4倍
            // 原来的32767阈值需要调整为16383（65535/4）
            if (diff > 16383) {
                diff -= 65536;
                ptr->carry--;
            } else if (diff < -16383) {
                diff += 65536;
                ptr->carry++;
            }
        }
        // 处理32位定时器的溢出（TI12模式 + 双边沿检测 = 4倍分辨率）
        else if (htim->Init.Period == 4294967295) {
            // 由于使用TI12模式和双边沿检测，分辨率提高4倍
            // 原来的2147483647阈值需要调整为1073741823（4294967295/4）
            if (diff > 1073741823) {
                diff -= 4294967296;
                ptr->carry--;
            } else if (diff < -1073741823) {
                diff += 4294967296;
                ptr->carry++;
            }
        }
        
        ptr->encoder_value += diff;
        ptr->last_count = current_count;
    }
}

/**
 * @brief 获取编码器值（返回实际值）
 * @param ptr 编码器指针
 * @return 编码器计数值
 */
static int32_t drv_encoder_get_value_return_impl(st_encoder_ptr ptr) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return 0;
    
    TIM_HandleTypeDef* htim = ptr->hw_ptr;
    
    // 读取当前计数值
    uint32_t current_count = __HAL_TIM_GET_COUNTER(htim);
    
    // 计算方向
    if (__HAL_TIM_IS_TIM_COUNTING_DOWN(htim)) {
        ptr->direction = ENCODER_DIRECTION_REVERSE;
    } else {
        ptr->direction = ENCODER_DIRECTION_FORWARD;
    }
    
    // 处理溢出
    if (current_count != ptr->last_count) {
        int32_t diff = (int32_t)current_count - (int32_t)ptr->last_count;
        
        // 处理16位定时器的溢出（TI12模式 + 双边沿检测 = 4倍分辨率）
        if (htim->Init.Period == 65535) {
            // 由于使用TI12模式和双边沿检测，分辨率提高4倍
            // 原来的32767阈值需要调整为16383（65535/4）
            if (diff > 16383) {
                diff -= 65536;
                ptr->carry--;
            } else if (diff < -16383) {
                diff += 65536;
                ptr->carry++;
            }
        }
        // 处理32位定时器的溢出（TI12模式 + 双边沿检测 = 4倍分辨率）
        else if (htim->Init.Period == 4294967295) {
            // 由于使用TI12模式和双边沿检测，分辨率提高4倍
            // 原来的2147483647阈值需要调整为1073741823（4294967295/4）
            if (diff > 1073741823) {
                diff -= 4294967296;
                ptr->carry--;
            } else if (diff < -1073741823) {
                diff += 4294967296;
                ptr->carry++;
            }
        }
        
        ptr->encoder_value += diff;
        ptr->last_count = current_count;
    }
    
    // 返回编码器计数值
    return ptr->encoder_value;
}

/**
 * @brief 获取编码器速度
 * @param ptr 编码器指针
 */
static void drv_encoder_get_speed_impl(st_encoder_ptr ptr) {
    if (ptr == NULL) return;
    
    // 实现速度计算逻辑
    // 基于时间差和位置差计算速度
    static uint32_t last_time = 0;
    uint32_t current_time = HAL_GetTick();
    
    if (last_time != 0) {
        uint32_t time_diff = current_time - last_time;
        if (time_diff > 0) {
            // 计算速度：脉冲数/毫秒 * 1000 = 脉冲数/秒
            // 由于使用TI12模式和双边沿检测，分辨率提高4倍
            // 速度 = (位置差 / 时间差) * 1000
            int32_t position_diff = ptr->encoder_value - ptr->last_count;
            ptr->speed = (uint32_t)((float)position_diff / (float)time_diff * 1000.0f);
        }
    }
    
    last_time = current_time;
}

/**
 * @brief 获取编码器方向
 * @param ptr 编码器指针
 * @return 编码器方向
 */
static et_EncoderDirection drv_encoder_get_direction_impl(st_encoder_ptr ptr) {
    if (ptr == NULL) return ENCODER_DIRECTION_FORWARD;
    return (et_EncoderDirection)ptr->direction;
}

/**
 * @brief 获取编码器状态
 * @param ptr 编码器指针
 * @return 编码器状态
 */
static et_EncoderState drv_encoder_get_state_impl(st_encoder_ptr ptr) {
    if (ptr == NULL) return ENCODER_STATE_STOPPED;
    return ptr->state;
}

/**
 * @brief 启动编码器
 * @param ptr 编码器指针
 * @param channel 通道掩码
 * @return 操作结果
 */
static int drv_encoder_start_impl(st_encoder_ptr ptr, uint32_t channel) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return -1;
    
    TIM_HandleTypeDef* htim = ptr->hw_ptr;
    
    // 分别启动编码器的两个通道
    if (HAL_TIM_Encoder_Start(htim, TIM_CHANNEL_1) != HAL_OK) {
        return -1;
    }
    if (HAL_TIM_Encoder_Start(htim, TIM_CHANNEL_2) != HAL_OK) {
        return -1;
    }
    
    ptr->state = ENCODER_STATE_RUNNING;
    return 0;
}

/**
 * @brief 停止编码器
 * @param ptr 编码器指针
 * @param channel 通道掩码
 * @return 操作结果
 */
static int drv_encoder_stop_impl(st_encoder_ptr ptr, uint32_t channel) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return -1;
    
    TIM_HandleTypeDef* htim = ptr->hw_ptr;
    
    // 分别停止编码器的两个通道
    if (HAL_TIM_Encoder_Stop(htim, TIM_CHANNEL_1) != HAL_OK) {
        return -1;
    }
    if (HAL_TIM_Encoder_Stop(htim, TIM_CHANNEL_2) != HAL_OK) {
        return -1;
    }
    
    ptr->state = ENCODER_STATE_STOPPED;
    return 0;
}

/**
 * @brief 重置编码器
 * @param ptr 编码器指针
 */
static void drv_encoder_reset_impl(st_encoder_ptr ptr) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return;
    
    TIM_HandleTypeDef* htim = ptr->hw_ptr;
    
    // 重置计数器
    __HAL_TIM_SET_COUNTER(htim, 0);
    
    // 重置编码器数据
    ptr->encoder_value = 0;
    ptr->carry = 0;
    ptr->last_count = 0;
    ptr->overflow = ENCODER_OVERFLOW_NONE;
}

/**
 * @brief 初始化编码器
 * @param ptr 编码器指针
 */
static void encoder_initialize_impl(st_encoder_ptr ptr) {
    if (ptr == NULL) return;
    
    // 初始化编码器数据
    ptr->direction = ENCODER_DIRECTION_FORWARD;
    ptr->carry = 0;
    ptr->encoder_value = 0;
    ptr->last_count = 0;
    ptr->speed = 0;
    ptr->state = ENCODER_STATE_STOPPED;
    ptr->overflow = ENCODER_OVERFLOW_NONE;
}

/**
 * @brief 配置编码器
 * @param ptr 编码器指针
 */
static void drv_encoder_configure_impl(st_encoder_ptr ptr) {
    if (ptr == NULL) return;
    
    // 配置函数指针
    ptr->encoder_get_value = drv_encoder_get_value_impl;
    ptr->get_value_return = drv_encoder_get_value_return_impl; 
    ptr->get_speed = drv_encoder_get_speed_impl;
    ptr->get_direction = drv_encoder_get_direction_impl;
    ptr->get_state = drv_encoder_get_state_impl;
    ptr->start = drv_encoder_start_impl;
    ptr->stop = drv_encoder_stop_impl;
    ptr->reset = drv_encoder_reset_impl;
    ptr->initialize = encoder_initialize_impl;
    ptr->configure = drv_encoder_configure_impl;
}

/**
 * @brief 创建编码器实例
 * @param ptr 编码器指针
 * @param encoder_id 编码器ID
 * @return 操作结果
 */
et_encoderError drv_encoder_create(st_encoder_ptr ptr, et_Encoder_id encoder_id) {
    // 重置错误状态
    last_error.code = ENCODER_ERROR_NONE;
    last_error.timer_instance = NULL;
    last_error.pin_pair = 0;
    last_error.conflicting_module = NULL;
    
    if (ptr == NULL) {
        last_error.code = ENCODER_ERROR_INVALID_TIMER;
        return ENCODER_ERROR_INVALID_TIMER;
    }
    
    if (encoder_id >= EncoderSum) {
        last_error.code = ENCODER_ERROR_INVALID_TIMER;
        return ENCODER_ERROR_INVALID_TIMER;
    }
    
    // 设置编码器ID
    ptr->id = encoder_id;
    
    // 设置硬件指针
    ptr->hw_ptr = &htim_encoder[encoder_id];
    
    // 配置函数指针
    ptr->configure = drv_encoder_configure_impl;
    ptr->initialize = encoder_initialize_impl;
    
    // 调用配置和初始化
    ptr->configure(ptr);
    ptr->initialize(ptr);
    
    return ENCODER_ERROR_NONE;
}

/**
 * @brief 获取编码器错误详情
 * @return 错误详情结构体
 */
st_encoderErrorDetail drv_encoder_get_last_error(void) {
    return last_error;
}

/**
 * @brief 编码器硬件初始化
 * @param timer_instance 定时器实例
 * @param pin_pair 引脚对编号
 * @param max_motor_rpm 电机最大转速 (RPM)
 * @param encoder_resolution 编码器分辨率 (脉冲/转)
 * @param period 周期值
 * @param filter 输入滤波器
 * @return 操作结果
 */
et_encoderError drv_encoder_hw_init(TIM_TypeDef* timer_instance, 
                                   et_EncoderPinPair pin_pair, 
                                   uint32_t max_motor_rpm, 
                                   uint32_t encoder_resolution, 
                                   uint32_t period, 
                                   uint8_t filter) {
    // 重置错误状态
    last_error.code = ENCODER_ERROR_NONE;
    last_error.timer_instance = NULL;
    last_error.pin_pair = 0;
    last_error.conflicting_module = NULL;
    
    if (timer_instance == NULL) {
        last_error.code = ENCODER_ERROR_INVALID_TIMER;
        return ENCODER_ERROR_INVALID_TIMER;
    }
    
    // 验证电机最大转速参数
    if (max_motor_rpm == 0 || max_motor_rpm > 100000) {  // 最大支持10万RPM
        last_error.code = ENCODER_ERROR_INVALID_MOTOR_RPM;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_INVALID_MOTOR_RPM;
    }
    
    // 验证编码器分辨率参数
    if (encoder_resolution == 0 || encoder_resolution > 100000) {  // 最大支持10万脉冲/转
        last_error.code = ENCODER_ERROR_INVALID_ENCODER_RESOLUTION;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_INVALID_ENCODER_RESOLUTION;
    }
    
    // 验证周期参数
    if (period == 0 || period > 0xFFFFFFFF) {
        last_error.code = ENCODER_ERROR_INVALID_PERIOD;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_INVALID_PERIOD;
    }
    
    // 验证滤波器参数
    if (filter > 15) {
        last_error.code = ENCODER_ERROR_INVALID_FILTER;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_INVALID_FILTER;
    }
    
    // 根据公式计算定时器频率：定时器频率 = 10 * [(电机最大转速/60) * 编码器分辨率 * 4]
    // 使用先乘后除的方式避免精度丢失
    uint32_t frequency = (10 * max_motor_rpm * encoder_resolution * 4) / 60;
    
    // 验证计算出的频率是否在有效范围内
    if (frequency == 0 || frequency > 168000000) {
        last_error.code = ENCODER_ERROR_INVALID_FREQUENCY;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_INVALID_FREQUENCY;
    }
    
    // 计算分频系数
    // 分频系数 = (系统时钟 / 目标频率) - 1
    uint32_t prescaler = (168000000 / frequency) - 1;
    
    // 验证分频系数是否在有效范围内
    if (prescaler > 65535) {
        last_error.code = ENCODER_ERROR_INVALID_FREQUENCY;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_INVALID_FREQUENCY;
    }
    
    // 查找可用的编码器ID
    et_Encoder_id encoder_id = Encoder0;
    for (int i = 0; i < EncoderSum; i++) {
        if (htim_encoder[i].Instance == NULL) {
            encoder_id = (et_Encoder_id)i;
            break;
        }
    }
    
    // 查找定时器在映射表中的索引
    int timer_index = -1;
    for (size_t i = 0; i < sizeof(encoder_pin_map)/sizeof(encoder_pin_map[0]); i++) {
        if (encoder_pin_map[i].tim_instance == timer_instance) {
            timer_index = i;
            break;
        }
    }
    
    if (timer_index == -1) {
        last_error.code = ENCODER_ERROR_INVALID_TIMER;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_INVALID_TIMER;
    }
    
    // 检查引脚对编号是否有效
    if (pin_pair >= ENCODER_PIN_PAIR_SUM || encoder_pin_map[timer_index].sets[pin_pair].tim_instance == NULL) {
        last_error.code = ENCODER_ERROR_INVALID_PIN_PAIR;
        last_error.timer_instance = timer_instance;
        last_error.pin_pair = pin_pair;
        return ENCODER_ERROR_INVALID_PIN_PAIR;
    }
    
    TIM_HandleTypeDef* htim = &htim_encoder[encoder_id];
    
    // 使能定时器时钟
    if (timer_instance == TIM1) {
        __HAL_RCC_TIM1_CLK_ENABLE();
    } else if (timer_instance == TIM2) {
        __HAL_RCC_TIM2_CLK_ENABLE();
    } else if (timer_instance == TIM3) {
        __HAL_RCC_TIM3_CLK_ENABLE();
    } else if (timer_instance == TIM4) {
        __HAL_RCC_TIM4_CLK_ENABLE();
    } else if (timer_instance == TIM5) {
        __HAL_RCC_TIM5_CLK_ENABLE();
    } else if (timer_instance == TIM8) {
        __HAL_RCC_TIM8_CLK_ENABLE();
    } else if (timer_instance == TIM15) {
        __HAL_RCC_TIM15_CLK_ENABLE();
    } else if (timer_instance == TIM16) {
        __HAL_RCC_TIM16_CLK_ENABLE();
    } else if (timer_instance == TIM17) {
        __HAL_RCC_TIM17_CLK_ENABLE();
    }
    
    // 配置定时器基本参数
    htim->Instance = timer_instance;
    htim->Init.Prescaler = prescaler;
    htim->Init.CounterMode = TIM_COUNTERMODE_UP;
    htim->Init.Period = period;
    htim->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    
    // 初始化定时器
    if (HAL_TIM_Base_Init(htim) != HAL_OK) {
        last_error.code = ENCODER_ERROR_TIMER_INIT_FAILED;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_TIMER_INIT_FAILED;
    }
    
    // 配置编码器模式
    TIM_Encoder_InitTypeDef sConfig = {0};
    sConfig.EncoderMode = TIM_ENCODERMODE_TI12;  // 使用TI1和TI2作为编码器输入
    sConfig.IC1Polarity = TIM_ICPOLARITY_BOTHEDGE;   // 检测上升沿和下降沿
    sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
    sConfig.IC1Filter = filter;
    sConfig.IC2Polarity = TIM_ICPOLARITY_BOTHEDGE;   // 检测上升沿和下降沿
    sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
    sConfig.IC2Filter = filter;
    
    if (HAL_TIM_Encoder_Init(htim, &sConfig) != HAL_OK) {
        last_error.code = ENCODER_ERROR_TIMER_INIT_FAILED;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_TIMER_INIT_FAILED;
    }
    
    // 配置主从同步
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    
    if (HAL_TIMEx_MasterConfigSynchronization(htim, &sMasterConfig) != HAL_OK) {
        last_error.code = ENCODER_ERROR_TIMER_INIT_FAILED;
        last_error.timer_instance = timer_instance;
        return ENCODER_ERROR_TIMER_INIT_FAILED;
    }
    
    // 初始化GPIO
    drv_encoder_gpio_init_by_map(&encoder_pin_map[timer_index].sets[pin_pair]);
    
    return ENCODER_ERROR_NONE;
}
