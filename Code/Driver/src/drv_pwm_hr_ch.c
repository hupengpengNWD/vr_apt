/**
  ******************************************************************************
  * @file:    drv_pwm_hr_ch.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * HRTIM高精度PWM通道驱动层实现
  ******************************************************************************
  */

#include "drv_pwm_hr_ch.h"

// HRTIM句柄
static HRTIM_HandleTypeDef hhrtim1;

// HRTIM引脚映射表
static const PwmHrPinMap pwm_hr_pin_map[] = {
    [PWM_HR_TIMER_A] = {
        .timer_id = PWM_HR_TIMER_A,
        .sets = {
            [0] = {
                .timer_id = PWM_HR_TIMER_A,
                .ch1 = {GPIOC, GPIO_PIN_8,  GPIO_AF3_HRTIM1},   // CHA1
                .ch2 = {GPIOC, GPIO_PIN_9,  GPIO_AF3_HRTIM1},   // CHA2
                .irq = 0
            }
        }
    },
    [PWM_HR_TIMER_B] = {
        .timer_id = PWM_HR_TIMER_B,
        .sets = {
            [0] = {
                .timer_id = PWM_HR_TIMER_B,
                .ch1 = {GPIOC, GPIO_PIN_10, GPIO_AF3_HRTIM1},  // CHB1
                .ch2 = {GPIOC, GPIO_PIN_11, GPIO_AF3_HRTIM1},  // CHB2
                .irq = 0
            }
        }
    },
    [PWM_HR_TIMER_C] = {
        .timer_id = PWM_HR_TIMER_C,
        .sets = {
            [0] = {
                .timer_id = PWM_HR_TIMER_C,
                .ch1 = {GPIOB, GPIO_PIN_12, GPIO_AF13_HRTIM1}, // CHC1
                .ch2 = {GPIOB, GPIO_PIN_13, GPIO_AF13_HRTIM1}, // CHC2
                .irq = 0
            }
        }
    },
    [PWM_HR_TIMER_D] = {
        .timer_id = PWM_HR_TIMER_D,
        .sets = {
            [0] = {
                .timer_id = PWM_HR_TIMER_D,
                .ch1 = {GPIOB, GPIO_PIN_14, GPIO_AF13_HRTIM1}, // CHD1
                .ch2 = {GPIOB, GPIO_PIN_15, GPIO_AF13_HRTIM1}, // CHD2
                .irq = 0
            }
        }
    },
    [PWM_HR_TIMER_E] = {
        .timer_id = PWM_HR_TIMER_E,
        .sets = {
            [0] = {
                .timer_id = PWM_HR_TIMER_E,
                .ch1 = {GPIOG, GPIO_PIN_2,  GPIO_AF3_HRTIM1},  // CHE1
                .ch2 = {GPIOG, GPIO_PIN_3,  GPIO_AF3_HRTIM1},  // CHE2
                .irq = 0
            }
        }
    },
    [PWM_HR_TIMER_F] = {
        .timer_id = PWM_HR_TIMER_F,
        .sets = {
            [0] = {
                .timer_id = PWM_HR_TIMER_F,
                .ch1 = {GPIOE, GPIO_PIN_9,  GPIO_AF3_HRTIM1},  // CHF1
                .ch2 = {GPIOE, GPIO_PIN_11, GPIO_AF3_HRTIM1},  // CHF2
                .irq = 0
            }
        }
    }
};

// 私有函数声明
static void pwm_hr_set_frequency_impl(st_pwm_hr_channel_ptr ptr, uint32_t frequency);
static void pwm_hr_set_duty_cycle_impl(st_pwm_hr_channel_ptr ptr, uint32_t duty_cycle);
static void pwm_hr_set_dead_time_impl(st_pwm_hr_channel_ptr ptr, uint32_t dead_time_ns);
static void pwm_hr_start_impl(st_pwm_hr_channel_ptr ptr);
static void pwm_hr_stop_impl(st_pwm_hr_channel_ptr ptr);
static void pwm_hr_enable_complementary_impl(st_pwm_hr_channel_ptr ptr, bool enable);
static void pwm_hr_gpio_init_by_map(const PwmHrPinSet* pin_set);

/**
 * @brief 根据引脚映射表初始化GPIO
 * @param pin_set 引脚集合指针
 */
static void pwm_hr_gpio_init_by_map(const PwmHrPinSet* pin_set) {
    if (pin_set == NULL) return;
    
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // 使能GPIO时钟
    if (pin_set->ch1.port == GPIOC) {
        __HAL_RCC_GPIOC_CLK_ENABLE();
    } else if (pin_set->ch1.port == GPIOB) {
        __HAL_RCC_GPIOB_CLK_ENABLE();
    } else if (pin_set->ch1.port == GPIOG) {
        __HAL_RCC_GPIOG_CLK_ENABLE();
    } else if (pin_set->ch1.port == GPIOE) {
        __HAL_RCC_GPIOE_CLK_ENABLE();
    }
    
    // 如果CH2在不同的端口，也需要使能其时钟
    if (pin_set->ch2.port != pin_set->ch1.port) {
        if (pin_set->ch2.port == GPIOC) {
            __HAL_RCC_GPIOC_CLK_ENABLE();
        } else if (pin_set->ch2.port == GPIOB) {
            __HAL_RCC_GPIOB_CLK_ENABLE();
        } else if (pin_set->ch2.port == GPIOG) {
            __HAL_RCC_GPIOG_CLK_ENABLE();
        } else if (pin_set->ch2.port == GPIOE) {
            __HAL_RCC_GPIOE_CLK_ENABLE();
        }
    }
    
    // 配置CH1引脚
    GPIO_InitStruct.Pin = pin_set->ch1.pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = pin_set->ch1.af;
    HAL_GPIO_Init(pin_set->ch1.port, &GPIO_InitStruct);
    
    // 配置CH2引脚
    GPIO_InitStruct.Pin = pin_set->ch2.pin;
    GPIO_InitStruct.Alternate = pin_set->ch2.af;
    HAL_GPIO_Init(pin_set->ch2.port, &GPIO_InitStruct);
}

/**
 * @brief 设置HRTIM PWM频率
 * @param ptr PWM通道指针
 * @param frequency 频率值 (Hz)
 */
static void pwm_hr_set_frequency_impl(st_pwm_hr_channel_ptr ptr, uint32_t frequency) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return;
    
    // HRTIM频率计算：fHRTIM = 170 MHz * 32 = 5.44 GHz
    // 周期值 = 5.44 GHz / 目标频率
    uint32_t target_freq = frequency;
    if (target_freq == 0) target_freq = 1000; // 默认1kHz
    
    uint32_t period = 5440000000ULL / target_freq;
    if (period > 65535) period = 65535; // 限制最大值
    
    ptr->period = period;
    
    // 更新主定时器周期
    HRTIM_TimeBaseCfgTypeDef sTimeBaseCfg = {0};
    sTimeBaseCfg.Period = period;
    sTimeBaseCfg.RepetitionCounter = 0;
    sTimeBaseCfg.PrescalerRatio = HRTIM_PRESCALERRATIO_DIV1;
    sTimeBaseCfg.Mode = HRTIM_MODE_CONTINUOUS;
    
    HAL_HRTIM_TimeBaseConfig(ptr->hw_ptr, HRTIM_TIMERINDEX_MASTER, &sTimeBaseCfg);
    
    // 更新对应定时器周期
    uint32_t timer_index = HRTIM_TIMERINDEX_TIMER_A + ptr->id;
    HAL_HRTIM_TimeBaseConfig(ptr->hw_ptr, timer_index, &sTimeBaseCfg);
}

/**
 * @brief 设置HRTIM PWM占空比
 * @param ptr PWM通道指针
 * @param duty_cycle 占空比 (0-100)
 */
static void pwm_hr_set_duty_cycle_impl(st_pwm_hr_channel_ptr ptr, uint32_t duty_cycle) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return;
    
    // 限制占空比范围
    if (duty_cycle > 100) duty_cycle = 100;
    ptr->duty_cycle = duty_cycle;
    
    // 计算比较值
    uint32_t compare_value = (ptr->period * duty_cycle) / 100;
    
    // 设置比较值
    uint32_t timer_index = HRTIM_TIMERINDEX_TIMER_A + ptr->id;
    HRTIM_CompareCfgTypeDef sCompareCfg = {0};
    sCompareCfg.CompareValue = compare_value;
    
    HAL_HRTIM_WaveformCompareConfig(ptr->hw_ptr, timer_index, HRTIM_COMPAREUNIT_1, &sCompareCfg);
}

/**
 * @brief 设置HRTIM PWM死区时间
 * @param ptr PWM通道指针
 * @param dead_time_ns 死区时间 (纳秒)
 */
static void pwm_hr_set_dead_time_impl(st_pwm_hr_channel_ptr ptr, uint32_t dead_time_ns) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return;
    
    ptr->dead_time_ns = dead_time_ns;
    
    // 计算死区时间时钟周期数
    // 184ps分辨率：dead_time_ns * 1000 / 0.184
    uint32_t dead_time_cycles = (dead_time_ns * 1000) / 184;
    if (dead_time_cycles > 65535) dead_time_cycles = 65535;
    
    // 配置死区时间
    uint32_t timer_index = HRTIM_TIMERINDEX_TIMER_A + ptr->id;
    HRTIM_DeadTimeCfgTypeDef sDeadTimeCfg = {0};
    sDeadTimeCfg.Prescaler = HRTIM_TIMDEADTIME_PRESCALERRATIO_DIV1;
    sDeadTimeCfg.RisingValue = dead_time_cycles;
    sDeadTimeCfg.RisingSign = HRTIM_TIMDEADTIME_RISINGSIGN_POSITIVE;
    sDeadTimeCfg.FallingValue = dead_time_cycles;
    sDeadTimeCfg.FallingSign = HRTIM_TIMDEADTIME_FALLINGSIGN_POSITIVE;
    
    HAL_HRTIM_DeadTimeConfig(ptr->hw_ptr, timer_index, &sDeadTimeCfg);
}

/**
 * @brief 启动HRTIM PWM
 * @param ptr PWM通道指针
 */
static void pwm_hr_start_impl(st_pwm_hr_channel_ptr ptr) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return;
    
    // 启动输出
    uint32_t output_mask = 0;
    if (ptr->id == PWM_HR_TIMER_A) {
        output_mask = HRTIM_OUTPUT_TA1 | HRTIM_OUTPUT_TA2;
    } else if (ptr->id == PWM_HR_TIMER_B) {
        output_mask = HRTIM_OUTPUT_TB1 | HRTIM_OUTPUT_TB2;
    } else if (ptr->id == PWM_HR_TIMER_C) {
        output_mask = HRTIM_OUTPUT_TC1 | HRTIM_OUTPUT_TC2;
    } else if (ptr->id == PWM_HR_TIMER_D) {
        output_mask = HRTIM_OUTPUT_TD1 | HRTIM_OUTPUT_TD2;
    } else if (ptr->id == PWM_HR_TIMER_E) {
        output_mask = HRTIM_OUTPUT_TE1 | HRTIM_OUTPUT_TE2;
    } else if (ptr->id == PWM_HR_TIMER_F) {
        output_mask = HRTIM_OUTPUT_TF1 | HRTIM_OUTPUT_TF2;
    }
    
    HAL_HRTIM_WaveformOutputStart(ptr->hw_ptr, output_mask);
    
    // 启动计数器
    uint32_t timer_mask = HRTIM_TIMERINDEX_MASTER | (1 << (ptr->id + 1));
    HAL_HRTIM_WaveformCounterStart(ptr->hw_ptr, timer_mask);
}

/**
 * @brief 停止HRTIM PWM
 * @param ptr PWM通道指针
 */
static void pwm_hr_stop_impl(st_pwm_hr_channel_ptr ptr) {
    if (ptr == NULL || ptr->hw_ptr == NULL) return;
    
    // 停止输出
    uint32_t output_mask = 0;
    if (ptr->id == PWM_HR_TIMER_A) {
        output_mask = HRTIM_OUTPUT_TA1 | HRTIM_OUTPUT_TA2;
    } else if (ptr->id == PWM_HR_TIMER_B) {
        output_mask = HRTIM_OUTPUT_TB1 | HRTIM_OUTPUT_TB2;
    } else if (ptr->id == PWM_HR_TIMER_C) {
        output_mask = HRTIM_OUTPUT_TC1 | HRTIM_OUTPUT_TC2;
    } else if (ptr->id == PWM_HR_TIMER_D) {
        output_mask = HRTIM_OUTPUT_TD1 | HRTIM_OUTPUT_TD2;
    } else if (ptr->id == PWM_HR_TIMER_E) {
        output_mask = HRTIM_OUTPUT_TE1 | HRTIM_OUTPUT_TE2;
    } else if (ptr->id == PWM_HR_TIMER_F) {
        output_mask = HRTIM_OUTPUT_TF1 | HRTIM_OUTPUT_TF2;
    }
    
    HAL_HRTIM_WaveformOutputStop(ptr->hw_ptr, output_mask);
    
    // 停止计数器
    uint32_t timer_mask = 1 << (ptr->id + 1);
    HAL_HRTIM_WaveformCounterStop(ptr->hw_ptr, timer_mask);
}

/**
 * @brief 启用/禁用互补输出
 * @param ptr PWM通道指针
 * @param enable 是否启用
 */
static void pwm_hr_enable_complementary_impl(st_pwm_hr_channel_ptr ptr, bool enable) {
    if (ptr == NULL) return;
    
    // HRTIM默认就是互补输出，这里主要用于控制通道掩码
    if (enable) {
        // 启用CH1和CH2
        ptr->channel_mask |= (1 << (ptr->id * 2)) | (1 << (ptr->id * 2 + 1));
    } else {
        // 只启用CH1
        ptr->channel_mask &= ~(1 << (ptr->id * 2 + 1));
    }
}

/**
 * @brief 创建HRTIM PWM通道
 * @param ptr PWM通道指针
 * @param timer_id 定时器ID
 * @return 操作结果
 */
uint8_t drv_pwm_hr_ch_create(st_pwm_hr_channel_ptr ptr, et_PwmHrTimer_id timer_id) {
    if (ptr == NULL || timer_id >= PWM_HR_TIMER_SUM) return 1;
    
    // 设置定时器ID
    ptr->id = timer_id;
    ptr->hw_ptr = &hhrtim1;
    
    // 初始化默认值
    ptr->frequency = 1000;      // 默认1kHz
    ptr->period = 5440;         // 默认周期值
    ptr->duty_cycle = 50;       // 默认50%占空比
    ptr->dead_time_ns = 500;    // 默认500ns死区时间
    ptr->channel_mask = 0;      // 默认无通道启用
    
    // 配置函数指针
    ptr->set_frequency = pwm_hr_set_frequency_impl;
    ptr->set_duty_cycle = pwm_hr_set_duty_cycle_impl;
    ptr->set_dead_time = pwm_hr_set_dead_time_impl;
    ptr->start = pwm_hr_start_impl;
    ptr->stop = pwm_hr_stop_impl;
    ptr->enable_complementary = pwm_hr_enable_complementary_impl;
    
    return 0;
}

/**
 * @brief HRTIM PWM硬件初始化
 * @return 操作结果
 */
uint8_t drv_pwm_hr_hw_init(void) {
    // 启用HRTIM时钟
    __HAL_RCC_HRTIM1_CLK_ENABLE();
    
    // HRTIM主配置
    hhrtim1.Instance = HRTIM1;
    hhrtim1.Init.HRTIMInterruptResquests = HRTIM_IT_NONE;
    hhrtim1.Init.SyncOptions = HRTIM_SYNCOPTION_NONE;
    
    if (HAL_HRTIM_Init(&hhrtim1) != HAL_OK) {
        return 1;
    }
    
    // 时间基准配置 (Master Timer)
    HRTIM_TimeBaseCfgTypeDef sTimeBaseCfg = {0};
    sTimeBaseCfg.Period = 5440;
    sTimeBaseCfg.RepetitionCounter = 0;
    sTimeBaseCfg.PrescalerRatio = HRTIM_PRESCALERRATIO_DIV1;
    sTimeBaseCfg.Mode = HRTIM_MODE_CONTINUOUS;
    
    if (HAL_HRTIM_TimeBaseConfig(&hhrtim1, HRTIM_TIMERINDEX_MASTER, &sTimeBaseCfg) != HAL_OK) {
        return 1;
    }
    
    // Timer A-F 配置
    HRTIM_TimerCfgTypeDef sTimerCfg = {0};
    sTimerCfg.InterruptRequests = HRTIM_TIM_IT_NONE;
    sTimerCfg.DMARequests = HRTIM_TIM_DMA_NONE;
    sTimerCfg.PushPull = HRTIM_TIMPUSHPULLMODE_DISABLED;
    sTimerCfg.FaultEnable = HRTIM_TIMFAULTENABLE_NONE;
    sTimerCfg.DeadTimeInsertion = HRTIM_TIMDEADTIMEINSERTION_ENABLED;
    sTimerCfg.DelayedProtectionMode = HRTIM_TIMDELAYEDPROTECTION_DISABLED;
    
    // 配置所有定时器
    for (int i = 0; i < PWM_HR_TIMER_SUM; i++) {
        uint32_t timer_index = HRTIM_TIMERINDEX_TIMER_A + i;
        
        if (HAL_HRTIM_WaveformTimerConfig(&hhrtim1, timer_index, &sTimerCfg) != HAL_OK) {
            return 1;
        }
        
        // 配置时间基准
        if (HAL_HRTIM_TimeBaseConfig(&hhrtim1, timer_index, &sTimeBaseCfg) != HAL_OK) {
            return 1;
        }
        
        // 配置输出
        HRTIM_OutputCfgTypeDef sOutputCfg = {0};
        sOutputCfg.Polarity = HRTIM_OUTPUTPOLARITY_HIGH;
        sOutputCfg.SetSource = HRTIM_OUTPUTSET_TIMPER;
        sOutputCfg.ResetSource = HRTIM_OUTPUTRESET_TIMCMP1;
        sOutputCfg.IdleMode = HRTIM_OUTPUTIDLEMODE_NONE;
        
        // 配置CH1和CH2输出
        uint32_t output1, output2;
        if (i == PWM_HR_TIMER_A) {
            output1 = HRTIM_OUTPUT_TA1; output2 = HRTIM_OUTPUT_TA2;
        } else if (i == PWM_HR_TIMER_B) {
            output1 = HRTIM_OUTPUT_TB1; output2 = HRTIM_OUTPUT_TB2;
        } else if (i == PWM_HR_TIMER_C) {
            output1 = HRTIM_OUTPUT_TC1; output2 = HRTIM_OUTPUT_TC2;
        } else if (i == PWM_HR_TIMER_D) {
            output1 = HRTIM_OUTPUT_TD1; output2 = HRTIM_OUTPUT_TD2;
        } else if (i == PWM_HR_TIMER_E) {
            output1 = HRTIM_OUTPUT_TE1; output2 = HRTIM_OUTPUT_TE2;
        } else if (i == PWM_HR_TIMER_F) {
            output1 = HRTIM_OUTPUT_TF1; output2 = HRTIM_OUTPUT_TF2;
        }
        
        if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, timer_index, output1, &sOutputCfg) != HAL_OK) {
            return 1;
        }
        if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, timer_index, output2, &sOutputCfg) != HAL_OK) {
            return 1;
        }
        
        // 设置初始占空比 (50%)
        uint32_t compare_value = sTimeBaseCfg.Period / 2;
        HRTIM_CompareCfgTypeDef sCompareCfg = {0};
        sCompareCfg.CompareValue = compare_value;
        
        if (HAL_HRTIM_WaveformCompareConfig(&hhrtim1, timer_index, HRTIM_COMPAREUNIT_1, &sCompareCfg) != HAL_OK) {
            return 1;
        }
        
        // 初始化GPIO
        pwm_hr_gpio_init_by_map(&pwm_hr_pin_map[i].sets[0]);
    }
    
    return 0;
}

/**
 * @brief HRTIM PWM通道配置
 * @param ptr PWM通道指针
 * @param frequency 频率 (Hz)
 * @param duty_cycle 占空比 (0-100)
 * @param dead_time_ns 死区时间 (纳秒)
 * @return 操作结果
 */
uint8_t drv_pwm_hr_ch_configure(st_pwm_hr_channel_ptr ptr, uint32_t frequency, uint32_t duty_cycle, uint32_t dead_time_ns) {
    if (ptr == NULL) return 1;
    
    // 设置参数
    ptr->frequency = frequency;
    ptr->duty_cycle = duty_cycle;
    ptr->dead_time_ns = dead_time_ns;
    
    // 应用配置
    ptr->set_frequency(ptr, frequency);
    ptr->set_duty_cycle(ptr, duty_cycle);
    ptr->set_dead_time(ptr, dead_time_ns);
    
    return 0;
}
