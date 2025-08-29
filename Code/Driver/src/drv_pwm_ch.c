/**
  ******************************************************************************
  * @file:    drv_pwm_ch.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "drv_pwm_ch.h"
#include <string.h>

/* 系统时钟频率 (170MHz) */
#define SYSTEM_CLOCK_FREQ 170000000

/* 引脚映射表（基于 LQFP100 封装） */
static const PwmPinMap pin_map[] = {
    [0] = {
        .tim_instance = TIM1,
        .sets = {
            [0] = {
                .tim_instance = TIM1,
                .ch1 = {GPIOA, GPIO_PIN_8,  GPIO_AF6_TIM1},   
                .ch2 = {GPIOA, GPIO_PIN_9,  GPIO_AF6_TIM1},   
                .ch3 = {GPIOA, GPIO_PIN_10, GPIO_AF6_TIM1},   
                .ch4 = {GPIOA, GPIO_PIN_11, GPIO_AF6_TIM1},   
                .ch1n = {GPIOB, GPIO_PIN_13, GPIO_AF6_TIM1},  
                .ch2n = {GPIOB, GPIO_PIN_0,  GPIO_AF6_TIM1},  
                .ch3n = {GPIOB, GPIO_PIN_1,  GPIO_AF6_TIM1},  
                .ch4n = {GPIOB, GPIO_PIN_12, GPIO_AF6_TIM1},  
                .irq = TIM1_UP_TIM16_IRQn
            },
            [1] = {
                .tim_instance = TIM1,
                .ch1 = {GPIOB, GPIO_PIN_13, GPIO_AF6_TIM1},   
                .ch2 = {GPIOB, GPIO_PIN_14, GPIO_AF6_TIM1},   
                .ch3 = {GPIOB, GPIO_PIN_15, GPIO_AF6_TIM1},   
                .ch4 = {GPIOA, GPIO_PIN_11, GPIO_AF6_TIM1},   
                .ch1n = {GPIOA, GPIO_PIN_7,  GPIO_AF6_TIM1},  
                .ch2n = {GPIOB, GPIO_PIN_0,  GPIO_AF6_TIM1},  
                .ch3n = {GPIOB, GPIO_PIN_1,  GPIO_AF6_TIM1},  
                .ch4n = {GPIOB, GPIO_PIN_12, GPIO_AF6_TIM1},  
                .irq = TIM1_UP_TIM16_IRQn
            }
        }
    },
    [1] = {
        .tim_instance = TIM2,
        .sets = {
            [0] = {
                .tim_instance = TIM2,
                .ch1 = {GPIOA, GPIO_PIN_0,  GPIO_AF1_TIM2},
                .ch2 = {GPIOA, GPIO_PIN_1,  GPIO_AF1_TIM2},
                .ch3 = {GPIOA, GPIO_PIN_2,  GPIO_AF1_TIM2},
                .ch4 = {GPIOA, GPIO_PIN_3,  GPIO_AF1_TIM2},
                .ch1n = {GPIOA, GPIO_PIN_15, GPIO_AF1_TIM2},
                .ch2n = {GPIOB, GPIO_PIN_3,  GPIO_AF1_TIM2},
                .ch3n = {GPIOB, GPIO_PIN_10, GPIO_AF1_TIM2},
                .ch4n = {GPIOB, GPIO_PIN_11, GPIO_AF1_TIM2},
                .irq = TIM2_IRQn
            },
            [1] = {
                .tim_instance = TIM2,
                .ch1 = {GPIOA, GPIO_PIN_15, GPIO_AF1_TIM2},
                .ch2 = {GPIOB, GPIO_PIN_3,  GPIO_AF1_TIM2},
                .ch3 = {GPIOB, GPIO_PIN_10, GPIO_AF1_TIM2},
                .ch4 = {GPIOB, GPIO_PIN_11, GPIO_AF1_TIM2},
                .ch1n = {GPIOA, GPIO_PIN_0,  GPIO_AF1_TIM2},
                .ch2n = {GPIOA, GPIO_PIN_1,  GPIO_AF1_TIM2},
                .ch3n = {GPIOA, GPIO_PIN_2,  GPIO_AF1_TIM2},
                .ch4n = {GPIOA, GPIO_PIN_3,  GPIO_AF1_TIM2},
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
                .ch3 = {GPIOB, GPIO_PIN_0,  GPIO_AF2_TIM3},
                .ch4 = {GPIOB, GPIO_PIN_1,  GPIO_AF2_TIM3},
                .ch1n = {GPIOB, GPIO_PIN_4,  GPIO_AF2_TIM3},
                .ch2n = {GPIOB, GPIO_PIN_5,  GPIO_AF2_TIM3},
                .ch3n = {GPIOB, GPIO_PIN_6,  GPIO_AF2_TIM3},
                .ch4n = {GPIOB, GPIO_PIN_7,  GPIO_AF2_TIM3},
                .irq = TIM3_IRQn
            },
            [1] = {
                .tim_instance = TIM3,
                .ch1 = {GPIOB, GPIO_PIN_4,  GPIO_AF2_TIM3},
                .ch2 = {GPIOB, GPIO_PIN_5,  GPIO_AF2_TIM3},
                .ch3 = {GPIOB, GPIO_PIN_6,  GPIO_AF2_TIM3},
                .ch4 = {GPIOB, GPIO_PIN_7,  GPIO_AF2_TIM3},
                .ch1n = {GPIOA, GPIO_PIN_6,  GPIO_AF2_TIM3},
                .ch2n = {GPIOA, GPIO_PIN_7,  GPIO_AF2_TIM3},
                .ch3n = {GPIOB, GPIO_PIN_0,  GPIO_AF2_TIM3},
                .ch4n = {GPIOB, GPIO_PIN_1,  GPIO_AF2_TIM3},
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
                .ch3 = {GPIOB, GPIO_PIN_8,  GPIO_AF2_TIM4},
                .ch4 = {GPIOB, GPIO_PIN_9,  GPIO_AF2_TIM4},
                .ch1n = {GPIOB, GPIO_PIN_12, GPIO_AF2_TIM4},
                .ch2n = {GPIOB, GPIO_PIN_13, GPIO_AF2_TIM4},
                .ch3n = {GPIOB, GPIO_PIN_14, GPIO_AF2_TIM4},
                .ch4n = {GPIOB, GPIO_PIN_15, GPIO_AF2_TIM4},
                .irq = TIM4_IRQn
            },
            [1] = {
                .tim_instance = TIM4,
                .ch1 = {GPIOB, GPIO_PIN_12, GPIO_AF2_TIM4},
                .ch2 = {GPIOB, GPIO_PIN_13, GPIO_AF2_TIM4},
                .ch3 = {GPIOB, GPIO_PIN_14, GPIO_AF2_TIM4},
                .ch4 = {GPIOB, GPIO_PIN_15, GPIO_AF2_TIM4},
                .ch1n = {GPIOB, GPIO_PIN_6,  GPIO_AF2_TIM4},
                .ch2n = {GPIOB, GPIO_PIN_7,  GPIO_AF2_TIM4},
                .ch3n = {GPIOB, GPIO_PIN_8,  GPIO_AF2_TIM4},
                .ch4n = {GPIOB, GPIO_PIN_9,  GPIO_AF2_TIM4},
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
                .ch3 = {GPIOA, GPIO_PIN_2,  GPIO_AF2_TIM5},
                .ch4 = {GPIOA, GPIO_PIN_3,  GPIO_AF2_TIM5},
                .ch1n = {GPIOA, GPIO_PIN_4,  GPIO_AF2_TIM5},
                .ch2n = {GPIOA, GPIO_PIN_5,  GPIO_AF2_TIM5},
                .ch3n = {GPIOA, GPIO_PIN_6,  GPIO_AF2_TIM5},
                .ch4n = {GPIOA, GPIO_PIN_7,  GPIO_AF2_TIM5},
                .irq = TIM5_IRQn
            },
            [1] = {
                .tim_instance = TIM5,
                .ch1 = {GPIOA, GPIO_PIN_4,  GPIO_AF2_TIM5},
                .ch2 = {GPIOA, GPIO_PIN_5,  GPIO_AF2_TIM5},
                .ch3 = {GPIOA, GPIO_PIN_6,  GPIO_AF2_TIM5},
                .ch4 = {GPIOA, GPIO_PIN_7,  GPIO_AF2_TIM5},
                .ch1n = {GPIOA, GPIO_PIN_0,  GPIO_AF2_TIM5},
                .ch2n = {GPIOA, GPIO_PIN_1,  GPIO_AF2_TIM5},
                .ch3n = {GPIOA, GPIO_PIN_2,  GPIO_AF2_TIM5},
                .ch4n = {GPIOA, GPIO_PIN_3,  GPIO_AF2_TIM5},
                .irq = TIM5_IRQn
            }
        }
    },
    [5] = {
        .tim_instance = TIM6,
        .sets = {
            [0] = {
                .tim_instance = TIM6,
                .ch1 = {NULL, 0, 0},   // TIM6无PWM通道
                .ch2 = {NULL, 0, 0},
                .ch3 = {NULL, 0, 0},
                .ch4 = {NULL, 0, 0},
                .ch1n = {NULL, 0, 0},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM6_DAC_IRQn
            },
            [1] = {
                .tim_instance = TIM6,
                .ch1 = {NULL, 0, 0},
                .ch2 = {NULL, 0, 0},
                .ch3 = {NULL, 0, 0},
                .ch4 = {NULL, 0, 0},
                .ch1n = {NULL, 0, 0},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM6_DAC_IRQn
            }
        }
    },
    [6] = {
        .tim_instance = TIM7,
        .sets = {
            [0] = {
                .tim_instance = TIM7,
                .ch1 = {NULL, 0, 0},   // TIM7无PWM通道
                .ch2 = {NULL, 0, 0},
                .ch3 = {NULL, 0, 0},
                .ch4 = {NULL, 0, 0},
                .ch1n = {NULL, 0, 0},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM7_DAC_IRQn
            },
            [1] = {
                .tim_instance = TIM7,
                .ch1 = {NULL, 0, 0},
                .ch2 = {NULL, 0, 0},
                .ch3 = {NULL, 0, 0},
                .ch4 = {NULL, 0, 0},
                .ch1n = {NULL, 0, 0},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM7_DAC_IRQn
            }
        }
    },
    [7] = {
        .tim_instance = TIM8,
        .sets = {
            [0] = {
                .tim_instance = TIM8,
                .ch1 = {GPIOA, GPIO_PIN_5,  GPIO_AF3_TIM8},
                .ch2 = {GPIOA, GPIO_PIN_6,  GPIO_AF3_TIM8},
                .ch3 = {GPIOA, GPIO_PIN_7,  GPIO_AF3_TIM8},
                .ch4 = {GPIOB, GPIO_PIN_0,  GPIO_AF3_TIM8},
                .ch1n = {GPIOA, GPIO_PIN_7,  GPIO_AF3_TIM8},
                .ch2n = {GPIOB, GPIO_PIN_0,  GPIO_AF3_TIM8},
                .ch3n = {GPIOB, GPIO_PIN_1,  GPIO_AF3_TIM8},
                .ch4n = {GPIOB, GPIO_PIN_2,  GPIO_AF3_TIM8},
                .irq = TIM8_UP_IRQn
            },
            [1] = {
                .tim_instance = TIM8,
                .ch1 = {GPIOA, GPIO_PIN_7,  GPIO_AF3_TIM8},
                .ch2 = {GPIOB, GPIO_PIN_0,  GPIO_AF3_TIM8},
                .ch3 = {GPIOB, GPIO_PIN_1,  GPIO_AF3_TIM8},
                .ch4 = {GPIOB, GPIO_PIN_2,  GPIO_AF3_TIM8},
                .ch1n = {GPIOA, GPIO_PIN_5,  GPIO_AF3_TIM8},
                .ch2n = {GPIOA, GPIO_PIN_6,  GPIO_AF3_TIM8},
                .ch3n = {GPIOA, GPIO_PIN_7,  GPIO_AF3_TIM8},
                .ch4n = {GPIOB, GPIO_PIN_0,  GPIO_AF3_TIM8},
                .irq = TIM8_UP_IRQn
            }
        }
    },
    [8] = {
        .tim_instance = TIM15,
        .sets = {
            [0] = {
                .tim_instance = TIM15,
                .ch1 = {GPIOF, GPIO_PIN_9,  GPIO_AF3_TIM15},
                .ch2 = {GPIOF, GPIO_PIN_10,  GPIO_AF3_TIM15},
                .ch3 = {NULL, 0, 0},   // TIM15只有2个通道
                .ch4 = {NULL, 0, 0},
                .ch1n = {NULL, 0, 0},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM1_BRK_TIM15_IRQn
            },
            [1] = {
                .tim_instance = TIM15,
                .ch1 = {GPIOF, GPIO_PIN_9,  GPIO_AF3_TIM15},
                .ch2 = {GPIOF, GPIO_PIN_10,  GPIO_AF3_TIM15},
                .ch3 = {NULL, 0, 0},
                .ch4 = {NULL, 0, 0},
                .ch1n = {NULL, 0, 0},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM1_BRK_TIM15_IRQn
            }
        }
    },
    [9] = {
        .tim_instance = TIM16,
        .sets = {
            [0] = {
                .tim_instance = TIM16,
                .ch1 = {GPIOE, GPIO_PIN_0,  GPIO_AF2_TIM16},
                .ch2 = {NULL, 0, 0},   // TIM16只有1个通道
                .ch3 = {NULL, 0, 0},
                .ch4 = {NULL, 0, 0},
                .ch1n = {GPIOB, GPIO_PIN_6,  GPIO_AF2_TIM16},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM1_UP_TIM16_IRQn
            },
            [1] = {
                .tim_instance = TIM16,
                .ch1 = {GPIOE, GPIO_PIN_0,  GPIO_AF2_TIM16},
                .ch2 = {NULL, 0, 0},
                .ch3 = {NULL, 0, 0},
                .ch4 = {NULL, 0, 0},
                .ch1n = {GPIOB, GPIO_PIN_6,  GPIO_AF2_TIM16},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM1_UP_TIM16_IRQn
            }
        }
    },
    [10] = {
        .tim_instance = TIM17,
        .sets = {
            [0] = {
                .tim_instance = TIM17,
                .ch1 = {GPIOB, GPIO_PIN_5,  GPIO_AF4_TIM17},
                .ch2 = {NULL, 0, 0},   // TIM17只有1个通道
                .ch3 = {NULL, 0, 0},
                .ch4 = {NULL, 0, 0},
                .ch1n = {GPIOB, GPIO_PIN_7,  GPIO_AF4_TIM17},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM1_TRG_COM_TIM17_IRQn
            },
            [1] = {
                .tim_instance = TIM17,
                .ch1 = {GPIOB, GPIO_PIN_5,  GPIO_AF4_TIM17},
                .ch2 = {NULL, 0, 0},
                .ch3 = {NULL, 0, 0},
                .ch4 = {NULL, 0, 0},
                .ch1n = {GPIOB, GPIO_PIN_7,  GPIO_AF4_TIM17},
                .ch2n = {NULL, 0, 0},
                .ch3n = {NULL, 0, 0},
                .ch4n = {NULL, 0, 0},
                .irq = TIM1_TRG_COM_TIM17_IRQn
            }
        }
    }    
};

/* 全局变量 */
static TIM_HandleTypeDef timer_handles[12] = {0};  // 定时器句柄数组

static st_pwm_channel pwm_ch_instances[12] = {0};  // PWM通道实例数组
static st_pwm_channel_ptr pwm_ch_head = NULL;     // 链表头指针

/**
 * @brief 创建PWM通道
 * @param ptr PWM通道结构体指针
 * @param timer_id 定时器ID
 * @param channel 通道号 (1-4)
 * @return PWM通道ID，失败返回PwmChSum
 */
et_PwmCh_id drv_pwm_ch_create(st_pwm_channel_ptr ptr, 
                              et_PwmTimer_id timer_id, 
                              uint8_t channel) {
    if (ptr == NULL || timer_id >= PwmTimerSum || channel < 1 || channel > 4) {
        return PwmChSum;
    }
    
    // 检查PWM定时器是否已初始化
    if (timer_handles[timer_id].Instance == NULL) {
        return PwmChSum;
    }
    
    // 查找空闲的PWM通道ID
    for (et_PwmCh_id i = 0; i < PwmChSum; i++) {
        if (pwm_ch_instances[i].config.state == PWM_CH_STATE_UNINITIALIZED) {
            // 初始化PWM通道结构体
            memset(ptr, 0, sizeof(st_pwm_channel));
            
            ptr->ch_id = i;
            ptr->config.timer_id = timer_id;
            ptr->config.channel = channel;
            ptr->config.duty_cycle = 0;
            ptr->config.polarity = PWM_CH_POLARITY_HIGH;
            ptr->config.enable_complementary = false;
            ptr->config.dead_time = 0;
            ptr->config.state = PWM_CH_STATE_INITIALIZED;
            ptr->config.ref_count = 1;
            
            // 获取PWM定时器句柄
            ptr->timer_handle = &timer_handles[timer_id];
            if (ptr->timer_handle == NULL) {
                return PwmChSum;
            }
            
            // 设置函数指针
            ptr->set_duty_cycle = drv_pwm_ch_set_duty_cycle_impl;
            ptr->set_polarity = drv_pwm_ch_set_polarity_impl;
            ptr->set_dead_time = drv_pwm_ch_set_dead_time_impl;
            ptr->enable_complementary = drv_pwm_ch_enable_complementary_impl;
            ptr->start = drv_pwm_ch_start_impl;
            ptr->stop = drv_pwm_ch_stop_impl;
            ptr->configure = drv_pwm_ch_configure_impl;
            
            ptr->get_id = drv_pwm_ch_get_id_impl;
            ptr->get_channel = drv_pwm_ch_get_channel_impl;
            ptr->get_duty_cycle = drv_pwm_ch_get_duty_cycle_impl;
            ptr->get_state = drv_pwm_ch_get_state_impl;
            
            // 复制到全局实例数组
            memcpy(&pwm_ch_instances[i], ptr, sizeof(st_pwm_channel));
            
            // 添加到链表
            ptr->next = pwm_ch_head;
            pwm_ch_head = ptr;
            
            return i;
        }
    }
    
    return PwmChSum;
}

/**
 * @brief 销毁PWM通道
 * @param ch_id PWM通道ID
 * @return 是否成功
 */
bool drv_pwm_ch_destroy(et_PwmCh_id ch_id) {
    if (ch_id >= PwmChSum) {
        return false;
    }
    
    if (pwm_ch_instances[ch_id].config.state == PWM_CH_STATE_UNINITIALIZED) {
        return false;
    }
    
    // 停止PWM通道
    drv_pwm_ch_stop_impl(&pwm_ch_instances[ch_id]);
    
    // 从链表中移除
    st_pwm_channel_ptr prev = NULL;
    st_pwm_channel_ptr current = pwm_ch_head;
    
    while (current != NULL) {
        if (current->ch_id == ch_id) {
            if (prev == NULL) {
                pwm_ch_head = current->next;
            } else {
                prev->next = current->next;
            }
            break;
        }
        prev = current;
        current = current->next;
    }
    
    // 重置实例
    memset(&pwm_ch_instances[ch_id], 0, sizeof(st_pwm_channel));
    pwm_ch_instances[ch_id].config.state = PWM_CH_STATE_UNINITIALIZED;
    
    return true;
}

/**
 * @brief 获取PWM通道实例
 * @param ch_id PWM通道ID
 * @return PWM通道实例指针，失败返回NULL
 */
st_pwm_channel_ptr drv_pwm_ch_get_instance(et_PwmCh_id ch_id) {
    if (ch_id >= PwmChSum) {
        return NULL;
    }
    
    if (pwm_ch_instances[ch_id].config.state == PWM_CH_STATE_UNINITIALIZED) {
        return NULL;
    }
    
    return &pwm_ch_instances[ch_id];
}

/**
 * @brief 设置PWM占空比
 * @param ptr PWM通道指针
 * @param duty_cycle 占空比 (0-100)
 */
void drv_pwm_ch_set_duty_cycle_impl(st_pwm_channel_ptr ptr, uint32_t duty_cycle) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    if (duty_cycle > 100) duty_cycle = 100;
    ptr->config.duty_cycle = duty_cycle;

    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(ptr->timer_handle);
    uint32_t ccr = (arr * duty_cycle) / 100;

    switch (ptr->config.channel) {
        case 1: __HAL_TIM_SET_COMPARE(ptr->timer_handle, TIM_CHANNEL_1, ccr); break;
        case 2: __HAL_TIM_SET_COMPARE(ptr->timer_handle, TIM_CHANNEL_2, ccr); break;
        case 3: __HAL_TIM_SET_COMPARE(ptr->timer_handle, TIM_CHANNEL_3, ccr); break;
        case 4: __HAL_TIM_SET_COMPARE(ptr->timer_handle, TIM_CHANNEL_4, ccr); break;
    }
}

/**
 * @brief 设置PWM极性
 * @param ptr PWM通道指针
 * @param polarity 极性
 */
void drv_pwm_ch_set_polarity_impl(st_pwm_channel_ptr ptr, et_pwm_ch_polarity polarity) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    ptr->config.polarity = polarity;
    uint32_t cc_pol = (polarity == PWM_CH_POLARITY_HIGH) ? TIM_OCPOLARITY_HIGH : TIM_OCPOLARITY_LOW;
    uint32_t ccn_pol = (polarity == PWM_CH_POLARITY_HIGH) ? TIM_OCNPOLARITY_HIGH : TIM_OCNPOLARITY_LOW;
    
    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCPolarity = cc_pol;
    sConfigOC.OCNPolarity = ccn_pol;
    
    switch (ptr->config.channel) {
        case 1: HAL_TIM_PWM_ConfigChannel(ptr->timer_handle, &sConfigOC, TIM_CHANNEL_1); break;
        case 2: HAL_TIM_PWM_ConfigChannel(ptr->timer_handle, &sConfigOC, TIM_CHANNEL_2); break;
        case 3: HAL_TIM_PWM_ConfigChannel(ptr->timer_handle, &sConfigOC, TIM_CHANNEL_3); break;
        case 4: HAL_TIM_PWM_ConfigChannel(ptr->timer_handle, &sConfigOC, TIM_CHANNEL_4); break;
    }
}

/**
 * @brief 设置死区时间
 * @param ptr PWM通道指针
 * @param dead_time 死区时间 (µs)
 */
void drv_pwm_ch_set_dead_time_impl(st_pwm_channel_ptr ptr, uint32_t dead_time) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    if (dead_time > 255) dead_time = 255;
    ptr->config.dead_time = dead_time;
    
    TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

    sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_ENABLE; 
    sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
    sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
    sBreakDeadTimeConfig.DeadTime = dead_time;
    sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
    sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;

    sBreakDeadTimeConfig.BreakFilter = 0;
    sBreakDeadTimeConfig.BreakAFMode = TIM_BREAK_AFMODE_INPUT;
    sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
    sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
    sBreakDeadTimeConfig.Break2Filter = 0;
    sBreakDeadTimeConfig.Break2AFMode = TIM_BREAK_AFMODE_INPUT;
    sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;    
    
    HAL_TIMEx_ConfigBreakDeadTime(ptr->timer_handle, &sBreakDeadTimeConfig);
}

/**
 * @brief 使能互补输出
 * @param ptr PWM通道指针
 * @param enable 是否使能
 */
void drv_pwm_ch_enable_complementary_impl(st_pwm_channel_ptr ptr, bool enable) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    // 更新互补输出使能状态
    ptr->config.enable_complementary = enable;
    
    // 注意：不再重复配置通道，因为基础配置已经在configure函数中完成
    // 互补输出的实际启用/禁用通过start/stop函数控制
    
    // 如果通道已经启动，需要重新启动以应用新的互补输出设置
    if (ptr->config.state == PWM_CH_STATE_RUNNING) {
        // 先停止
        switch (ptr->config.channel) {
            case 1: 
                HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_1);
                if (enable) HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_1);
                break;
            case 2: 
                HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_2);
                if (enable) HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_2);
                break;
            case 3: 
                HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_3);
                if (enable) HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_3);
                break;
            case 4: 
                HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_4);
                if (enable) HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_4);
                break;
        }
        
        // 再启动
        switch (ptr->config.channel) {
            case 1: 
                HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_1);
                if (enable) HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_1);
                break;
            case 2: 
                HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_2);
                if (enable) HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_2);
                break;
            case 3: 
                HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_3);
                if (enable) HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_3);
                break;
            case 4: 
                HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_4);
                if (enable) HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_4);
                break;
        }
    }
}

/**
 * @brief 启动PWM通道
 * @param ptr PWM通道指针
 */
void drv_pwm_ch_start_impl(st_pwm_channel_ptr ptr) {
    
    if (ptr == NULL || ptr->timer_handle == NULL) 
        return;
    
    switch (ptr->config.channel) {
        case 1: 
            HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_1);
            // 如果启用了互补输出，同时启动互补通道
            if (ptr->config.enable_complementary) {
                HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_1);
            }
            break;
        case 2: 
            HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_2);
            if (ptr->config.enable_complementary) {
                HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_2);
            }
            break;
        case 3: 
            HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_3);
            if (ptr->config.enable_complementary) {
                HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_3);
            }
            break;
        case 4: 
            HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_4);
            if (ptr->config.enable_complementary) {
                HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_4);
            }
            break;
    }
    
    ptr->config.state = PWM_CH_STATE_RUNNING;
}

/**
 * @brief 停止PWM通道
 * @param ptr PWM通道指针
 */
void drv_pwm_ch_stop_impl(st_pwm_channel_ptr ptr) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    switch (ptr->config.channel) {
        case 1: 
            HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_1);
            // 如果启用了互补输出，同时停止互补通道
            if (ptr->config.enable_complementary) {
                HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_1);
            }
            break;
        case 2: 
            HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_2);
            if (ptr->config.enable_complementary) {
                HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_2);
            }
            break;
        case 3: 
            HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_3);
            if (ptr->config.enable_complementary) {
                HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_3);
            }
            break;
        case 4: 
            HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_4);
            if (ptr->config.enable_complementary) {
                HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_4);
            }
            break;
    }
    
    ptr->config.state = PWM_CH_STATE_STOPPED;
}

/**
 * @brief 启动主通道（不包含互补通道）
 * @param ptr PWM通道指针
 */
void drv_pwm_ch_start_main_channel_impl(st_pwm_channel_ptr ptr) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    switch (ptr->config.channel) {
        case 1: 
            HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_1);
            break;
        case 2: 
            HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_2);
            break;
        case 3: 
            HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_3);
            break;
        case 4: 
            HAL_TIM_PWM_Start(ptr->timer_handle, TIM_CHANNEL_4);
            break;
    }
    
    ptr->config.state = PWM_CH_STATE_RUNNING;
}

/**
 * @brief 停止主通道（不包含互补通道）
 * @param ptr PWM通道指针
 */
void drv_pwm_ch_stop_main_channel_impl(st_pwm_channel_ptr ptr) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    switch (ptr->config.channel) {
        case 1: 
            HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_1);
            break;
        case 2: 
            HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_2);
            break;
        case 3: 
            HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_3);
            break;
        case 4: 
            HAL_TIM_PWM_Stop(ptr->timer_handle, TIM_CHANNEL_4);
            break;
    }
    
    ptr->config.state = PWM_CH_STATE_STOPPED;
}

/**
 * @brief 启动互补通道
 * @param ptr PWM通道指针
 */
void drv_pwm_ch_start_complementary_channel_impl(st_pwm_channel_ptr ptr) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    switch (ptr->config.channel) {
        case 1: 
            HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_1);
            break;
        case 2: 
            HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_2);
            break;
        case 3: 
            HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_3);
            break;
        case 4: 
            HAL_TIMEx_PWMN_Start(ptr->timer_handle, TIM_CHANNEL_4);
            break;
    }
}

/**
 * @brief 停止互补通道
 * @param ptr PWM通道指针
 */
void drv_pwm_ch_stop_complementary_channel_impl(st_pwm_channel_ptr ptr) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    switch (ptr->config.channel) {
        case 1: 
            HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_1);
            break;
        case 2: 
            HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_2);
            break;
        case 3: 
            HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_3);
            break;
        case 4: 
            HAL_TIMEx_PWMN_Stop(ptr->timer_handle, TIM_CHANNEL_4);
            break;
    }
}

/**
 * @brief 配置PWM通道
 * @param ptr PWM通道指针
 */
void drv_pwm_ch_configure_impl(st_pwm_channel_ptr ptr) {
    if (ptr == NULL || ptr->timer_handle == NULL) return;
    
    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;
    sConfigOC.OCPolarity = (ptr->config.polarity == PWM_CH_POLARITY_HIGH) ? TIM_OCPOLARITY_HIGH : TIM_OCPOLARITY_LOW;
    sConfigOC.OCNPolarity = (ptr->config.polarity == PWM_CH_POLARITY_HIGH) ? TIM_OCNPOLARITY_HIGH : TIM_OCNPOLARITY_LOW;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE; 
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    
    // bool has_complementary = (ptr->timer_handle->Instance == TIM1 || 
    //                          ptr->timer_handle->Instance == TIM8 ||
    //                          ptr->timer_handle->Instance == TIM16 ||
    //                          ptr->timer_handle->Instance == TIM17);
    
    // if (has_complementary) {
    //     sConfigOC.OCNPolarity = (ptr->config.polarity == PWM_CH_POLARITY_HIGH) ? TIM_OCNPOLARITY_HIGH : TIM_OCNPOLARITY_LOW;
    //     sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    // }

    // 基础PWM通道配置（包含互补输出配置）
    switch (ptr->config.channel) {
        case 1: HAL_TIM_PWM_ConfigChannel(ptr->timer_handle, &sConfigOC, TIM_CHANNEL_1); break;
        case 2: HAL_TIM_PWM_ConfigChannel(ptr->timer_handle, &sConfigOC, TIM_CHANNEL_2); break;
        case 3: HAL_TIM_PWM_ConfigChannel(ptr->timer_handle, &sConfigOC, TIM_CHANNEL_3); break;
        case 4: HAL_TIM_PWM_ConfigChannel(ptr->timer_handle, &sConfigOC, TIM_CHANNEL_4); break;
    }
    
    // 配置完成后，记录配置状态
    ptr->config.state = PWM_CH_STATE_INITIALIZED;
}

/**
 * @brief 获取PWM通道ID
 * @param ptr PWM通道指针
 * @return 通道ID
 */
uint8_t drv_pwm_ch_get_id_impl(st_pwm_channel_ptr ptr) {
    return ptr ? ptr->ch_id : 0;
}

/**
 * @brief 获取PWM通道号
 * @param ptr PWM通道指针
 * @return 通道号
 */
uint8_t drv_pwm_ch_get_channel_impl(st_pwm_channel_ptr ptr) {
    return ptr ? ptr->config.channel : 0;
}

/**
 * @brief 获取PWM占空比
 * @param ptr PWM通道指针
 * @return 占空比
 */
uint32_t drv_pwm_ch_get_duty_cycle_impl(st_pwm_channel_ptr ptr) {
    return ptr ? ptr->config.duty_cycle : 0;
}

/**
 * @brief 获取PWM通道状态
 * @param ptr PWM通道指针
 * @return 通道状态
 */
et_pwm_ch_state drv_pwm_ch_get_state_impl(st_pwm_channel_ptr ptr) {
    return ptr ? ptr->config.state : PWM_CH_STATE_UNINITIALIZED;
}

/**
 * @brief 注册更新回调函数
 * @param ptr PWM通道指针
 * @param cb 回调函数
 * @param arg 回调参数
 */
void drv_pwm_ch_register_update_callback_impl(st_pwm_channel_ptr ptr, 
                                             void (*cb)(st_pwm_channel_ptr, void*), 
                                             void* arg) {
    if (ptr) {
        ptr->update_callback = cb;
        ptr->callback_arg = arg;
    }
}

/**
 * @brief 注册错误回调函数
 * @param ptr PWM通道指针
 * @param cb 回调函数
 * @param arg 回调参数
 */
void drv_pwm_ch_register_error_callback_impl(st_pwm_channel_ptr ptr, 
                                            void (*cb)(st_pwm_channel_ptr, uint32_t, void*), 
                                            void* arg) {
    if (ptr) {
        ptr->error_callback = cb;
        ptr->callback_arg = arg;
    }
}

/**
 * @brief PWM硬件初始化接口
 * @param tim_instance 定时器实例指针 (void* 避免依赖具体硬件)
 * @param frequency 频率 (Hz)
 * @param prescaler 预分频值
 * @param period 周期值
 * @param timer_id PWM定时器ID
 * @param pin_set 引脚组选择 (0-1)
 * @param channels_mask 需要初始化的通道掩码 (bit0=CH1, bit1=CH2, bit2=CH3, bit3=CH4, bit4=CH1N, bit5=CH2N, bit6=CH3N, bit7=CH4N)
 * @return PWM通道ID，失败返回PwmChSum
 */
et_PwmCh_id drv_pwm_hw_init(void* tim_instance, 
                            uint32_t frequency, 
                            uint8_t prescaler, 
                            uint32_t period, 
                            et_PwmTimer_id timer_id,
                            uint8_t pin_set,
                            uint8_t channels_mask) {
    if (tim_instance == NULL || timer_id >= PwmTimerSum || pin_set >= 2) {
        return PwmChSum;
    }
    
    // 查找GPIO配置
    const PwmPinMap* pin_map_entry = &pin_map[timer_id];
    if (pin_map_entry->tim_instance != (TIM_TypeDef*)tim_instance) {
        return PwmChSum;
    }
    
    const PwmPinSet* pin_set_config = &pin_map_entry->sets[pin_set];
    
    // 启用定时器时钟
    if (tim_instance == TIM1) {
        __HAL_RCC_TIM1_CLK_ENABLE();
    } else if (tim_instance == TIM2) {
        __HAL_RCC_TIM2_CLK_ENABLE();
    } else if (tim_instance == TIM3) {
        __HAL_RCC_TIM3_CLK_ENABLE();
    } else if (tim_instance == TIM4) {
        __HAL_RCC_TIM4_CLK_ENABLE();
    } else if (tim_instance == TIM5) {
        __HAL_RCC_TIM5_CLK_ENABLE();
    } else if (tim_instance == TIM6) {
        __HAL_RCC_TIM6_CLK_ENABLE();
    } else if (tim_instance == TIM7) {
        __HAL_RCC_TIM7_CLK_ENABLE();
    } else if (tim_instance == TIM8) {
        __HAL_RCC_TIM8_CLK_ENABLE();
    } else if (tim_instance == TIM15) {
        __HAL_RCC_TIM15_CLK_ENABLE();
    } else if (tim_instance == TIM16) {
        __HAL_RCC_TIM16_CLK_ENABLE();
    } else if (tim_instance == TIM17) {
        __HAL_RCC_TIM17_CLK_ENABLE();
    } else {
        return PwmChSum;
    }
    
    // 只初始化指定的通道引脚
    const PinConfig* pins[] = {
        &pin_set_config->ch1, &pin_set_config->ch2, &pin_set_config->ch3, &pin_set_config->ch4,
        &pin_set_config->ch1n, &pin_set_config->ch2n, &pin_set_config->ch3n, &pin_set_config->ch4n
    };
    
    for (int i = 0; i < 8; i++) {
        // 检查该通道是否在掩码中
        if ((channels_mask & (1 << i)) && pins[i]->port != NULL) {
            // 启用GPIO时钟
            if (pins[i]->port == GPIOA) {
                __HAL_RCC_GPIOA_CLK_ENABLE();
            } else if (pins[i]->port == GPIOB) {
                __HAL_RCC_GPIOB_CLK_ENABLE();
            } else if (pins[i]->port == GPIOC) {
                __HAL_RCC_GPIOC_CLK_ENABLE();
            } else if (pins[i]->port == GPIOD) {
                __HAL_RCC_GPIOD_CLK_ENABLE();
            } else if (pins[i]->port == GPIOE) {
                __HAL_RCC_GPIOE_CLK_ENABLE();
            } else if (pins[i]->port == GPIOF) {
                __HAL_RCC_GPIOF_CLK_ENABLE();
            }
            
            // 配置GPIO引脚
            GPIO_InitTypeDef GPIO_InitStruct = {0};
            GPIO_InitStruct.Pin = pins[i]->pin;
            GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
            GPIO_InitStruct.Pull = GPIO_NOPULL;
            GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
            GPIO_InitStruct.Alternate = pins[i]->af;
            HAL_GPIO_Init(pins[i]->port, &GPIO_InitStruct);
        }
    }
    
    // 配置定时器句柄 
    timer_handles[timer_id].Instance = (TIM_TypeDef*)tim_instance;
    timer_handles[timer_id].Init.Prescaler = prescaler;
    timer_handles[timer_id].Init.CounterMode = TIM_COUNTERMODE_UP;   
    timer_handles[timer_id].Init.Period = period;
    timer_handles[timer_id].Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;        
    timer_handles[timer_id].Init.RepetitionCounter = 0;
    timer_handles[timer_id].Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;   
    
    // 调用HAL库初始化定时器基础功能
    if (HAL_TIM_Base_Init(&timer_handles[timer_id]) != HAL_OK) {
        return PwmChSum;
    }
    
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    if (HAL_TIM_ConfigClockSource(&timer_handles[timer_id], &sClockSourceConfig) != HAL_OK)
    {
        return PwmChSum;
    }

    // 调用HAL库初始化PWM功能
    if (HAL_TIM_PWM_Init(&timer_handles[timer_id]) != HAL_OK) {
        return PwmChSum;
    }


    TIM_MasterConfigTypeDef sMasterConfig = {0};
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET; 
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE; // 禁用主从模式，TIM15独立运行。
    if (HAL_TIMEx_MasterConfigSynchronization(&timer_handles[timer_id], &sMasterConfig) != HAL_OK)
    {
        return PwmChSum;
    }
#if PWM_ENABLE_UPDATE_INTERRUPT
    // 启动定时器并启用更新中断（用于触发回调分发）
    __HAL_TIM_CLEAR_IT(&timer_handles[timer_id], TIM_IT_UPDATE);
    __HAL_TIM_ENABLE_IT(&timer_handles[timer_id], TIM_IT_UPDATE);
    if (HAL_TIM_Base_Start_IT(&timer_handles[timer_id]) != HAL_OK) {
        return PwmChSum;
    }
#else
    // 启动定时器但不启用更新中断（仅PWM输出，无回调）
    if (HAL_TIM_Base_Start(&timer_handles[timer_id]) != HAL_OK) {
        return PwmChSum;
    }
#endif

    // 使能对应 NVIC 中断并设置优先级（与 FreeRTOS 兼容，优先级数值>=5）
#if PWM_ENABLE_UPDATE_INTERRUPT
    if (tim_instance == TIM1) {
        HAL_NVIC_SetPriority(TIM1_UP_TIM16_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(TIM1_UP_TIM16_IRQn);
    } else if (tim_instance == TIM2) {
        HAL_NVIC_SetPriority(TIM2_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(TIM2_IRQn);
    } else if (tim_instance == TIM3) {
        HAL_NVIC_SetPriority(TIM3_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(TIM3_IRQn);
    } else if (tim_instance == TIM4) {
        HAL_NVIC_SetPriority(TIM4_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(TIM4_IRQn);
    } else if (tim_instance == TIM5) {
        HAL_NVIC_SetPriority(TIM5_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(TIM5_IRQn);
    } else if (tim_instance == TIM8) {
        HAL_NVIC_SetPriority(TIM8_UP_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(TIM8_UP_IRQn);
    } else if (tim_instance == TIM15) {
        HAL_NVIC_SetPriority(TIM1_BRK_TIM15_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(TIM1_BRK_TIM15_IRQn);
    } else if (tim_instance == TIM16) {
        HAL_NVIC_SetPriority(TIM1_UP_TIM16_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(TIM1_UP_TIM16_IRQn);
    } else if (tim_instance == TIM17) {
        HAL_NVIC_SetPriority(TIM1_TRG_COM_TIM17_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(TIM1_TRG_COM_TIM17_IRQn);
    }
#endif
    
    // 返回定时器ID作为成功标志
    return (et_PwmCh_id)timer_id;
}

/**
 * @brief 在定时器更新中断中分发 PWM 更新回调
 * @param tim_instance 产生中断的定时器实例
 */
void drv_pwm_dispatch_timer_update(TIM_TypeDef* tim_instance) {
    st_pwm_channel_ptr node = pwm_ch_head;
    while (node) {
        if (node->timer_handle && node->timer_handle->Instance == tim_instance) {
            if (node->update_callback) {
                node->update_callback(node, node->callback_arg);
            }
        }
        node = node->next;
    }
}

/**
 * @brief PWM硬件初始化接口（向后兼容版本，初始化所有通道）
 * @param tim_instance 定时器实例指针
 * @param frequency 频率 (Hz)
 * @param prescaler 预分频值
 * @param period 周期值
 * @param timer_id PWM定时器ID
 * @param pin_set 引脚组选择 (0-1)
 * @return PWM通道ID，失败返回PwmChSum
 */
et_PwmCh_id drv_pwm_hw_init_all_channels(void* tim_instance, 
                                        uint32_t frequency, 
                                        uint8_t prescaler, 
                                        uint32_t period, 
                                        et_PwmTimer_id timer_id,
                                        uint8_t pin_set) {
    // 初始化所有通道 (0xFF = 11111111b)
    return drv_pwm_hw_init(tim_instance, frequency, prescaler, period, timer_id, pin_set, 0xFF);
}

/**
 * @brief 获取定时器句柄
 * @param timer_id PWM定时器ID
 * @return 定时器句柄指针，失败返回NULL
 */
void* drv_pwm_get_timer_handle(et_PwmTimer_id timer_id) {
    if (timer_id >= PwmTimerSum) {
        return NULL;
    }
    
    if (timer_handles[timer_id].Instance == NULL) {
        return NULL;
    }
    
    return &timer_handles[timer_id];
}

/**
 * @brief 获取GPIO配置
 * @param timer_id PWM定时器ID
 * @param pin_set 引脚组选择 (0-1)
 * @param channel 通道号 (1-4, 5=CH1N, 6=CH2N, 7=CH3N, 8=CH4N)
 * @return GPIO配置指针，失败返回NULL
 */
const PinConfig* drv_pwm_get_pin_config(et_PwmTimer_id timer_id, uint8_t pin_set, uint8_t channel) {
    if (timer_id >= PwmTimerSum || pin_set >= 2 || channel < 1 || channel > 8) {
        return NULL;
    }
    
    const PwmPinMap* pin_map_entry = &pin_map[timer_id];
    const PwmPinSet* pin_set_config = &pin_map_entry->sets[pin_set];
    
    const PinConfig* pin_config = NULL;
    switch (channel) {
        case 1: pin_config = &pin_set_config->ch1; break;
        case 2: pin_config = &pin_set_config->ch2; break;
        case 3: pin_config = &pin_set_config->ch3; break;
        case 4: pin_config = &pin_set_config->ch4; break;
        case 5: pin_config = &pin_set_config->ch1n; break;
        case 6: pin_config = &pin_set_config->ch2n; break;
        case 7: pin_config = &pin_set_config->ch3n; break;
        case 8: pin_config = &pin_set_config->ch4n; break;
        default: return NULL;
    }
    
    if (pin_config->port == NULL) {
        return NULL;
    }
    
    return pin_config;
}

 
/*---End of File----------------------------------------------------*/
