/**
  ******************************************************************************
  * @file:    main.c
  * @brief:   Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

#include "stm32g4xx_hal.h"
#include "cmsis_os.h"

#include "drv_timer_countdown.h"
#include "drv_gpio_input.h"
#include "drv_gpio_output.h"
#include "drv_pwm_ch.h"
#include "drv_encoder.h"
#include "drv_pwm_hr_ch.h"
#include "drv_adc_tim_dma.h"

#include "maintain.h"
#include "protector.h"
#include "manual.h"
#include "com.h"
#include "motor.h"
#include "bldc.h"
#include "encoder.h"
#include "bms.h"
#include "power.h"

// 外部变量声明
extern TIM_HandleTypeDef htim6;
extern TIM_HandleTypeDef htim_timer_countdown;
extern void SystemClock_Config(void);


/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void) {

    /* 当前分支：motor分支 */
    HAL_Init();
    SystemClock_Config();

    /* 硬件初始化 */
    drv_gpio_output_hw_init(GPIOC, GPIO_PIN_0, GPIO_MODE_OUTPUT_PP, GPIO_NOPULL, 0);
    drv_gpio_output_hw_init(GPIOC, GPIO_PIN_1, GPIO_MODE_OUTPUT_PP, GPIO_NOPULL, 0);
#if MOTOR_ENABLE_GPIO_PWM_CONTROL
    drv_gpio_output_hw_init(GPIOC, GPIO_PIN_13, GPIO_MODE_OUTPUT_PP, GPIO_NOPULL, 0); 
#endif
    drv_gpio_output_hw_init(GPIOE, GPIO_PIN_4, GPIO_MODE_OUTPUT_PP, GPIO_PULLDOWN, 0); 
    drv_gpio_output_hw_init(GPIOE, GPIO_PIN_7, GPIO_MODE_OUTPUT_PP, GPIO_PULLDOWN, 0); 
    drv_gpio_output_hw_init(GPIOE, GPIO_PIN_8, GPIO_MODE_OUTPUT_PP, GPIO_PULLDOWN, 0); 
    drv_gpio_output_hw_init(GPIOE, GPIO_PIN_10, GPIO_MODE_OUTPUT_PP, GPIO_PULLDOWN, 0); 
    drv_timer_countdown_hw_init(TIM7, TIMER_COUNTDOWN_DEFAULT_PRESCALER);
    drv_gpio_input_hw_init(GPIOB, GPIO_PIN_8, GPIO_PULLDOWN, 0);
    drv_uart_dma_hw_init(USART1, UART_DMA_DEFAULT_BAUDRATE, 0, DMA1_Channel4, DMA_REQUEST_USART1_TX, DMA1_Channel5, DMA_REQUEST_USART1_RX, Uart0);
    drv_uart_dma_hw_init(USART2, UART_DMA_DEFAULT_BAUDRATE, 1, DMA1_Channel7, DMA_REQUEST_USART2_TX, DMA1_Channel6, DMA_REQUEST_USART2_RX, Uart1);
    // drv_pwm_hw_init((void*)TIM1, 1000, 169, 999, PwmTimer0, 0, PWM_CH_MASK_CH1 | PWM_CH_MASK_CH1N);
    drv_pwm_hw_init((void*)TIM15, 20000, 169, 999, PwmTimer8, 0, PWM_CH_MASK_CH1 | PWM_CH_MASK_CH2);
    // drv_encoder_hw_init(TIM3, ENCODER_PIN_PAIR_0, 9900, 11, 65535, 0); 
    // drv_pwm_hr_hw_init();
    // drv_adc_tim_dma_hw_init(TIM1, 100, DMA1_Channel1, ADC1, (1 << BMS_ADC_VOLTAGE_CHANNEL) | (1 << BMS_ADC_CURRENT_CHANNEL)); 
    // drv_adc_tim_dma_hw_init(TIM2, 1000, DMA1_Channel2, ADC2, (1 << POWER_ADC_VOLTAGE_IN_CHANNEL) | (1 << POWER_ADC_CURRENT_CHANNEL) | (1 << POWER_ADC_VOLTAGE_OUT_CHANNEL) | (1 << POWER_ADC_CURRENT_OUT_CHANNEL)); 

    /* rtos初始化 */
    osKernelInitialize();
    
    /* 任务初始化 */ 
    maintain_task_init();  // 初始化维护任务 - 必须先初始化
    com_task_init();
    protector_task_init();
    manual_task_init();
    motor_task_init();  
    // encoder_task_init();   
    // bldc_task_init();       
    // bms_task_init();      
    // power_task_init();

    
    /* 启动rtos */
    osKernelStart();

    for(;;);
}


/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV2;
    RCC_OscInitStruct.PLL.PLLN = 85;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        __disable_irq();
        while (1) {}
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) {
        __disable_irq();
        while (1) {}
    }
}

/**
  * @brief This function handles Non maskable interrupt.
  */
void configureTimerForRunTimeStats(void) 
{

}


/**
  * @brief This function handles Non maskable interrupt.
  */
unsigned long getRunTimeCounterValue(void) 
{
    return HAL_GetTick();
}

/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  while (1){}
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  while (1){}
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  while (1){}
}

/**
  * @brief This function handles Prefetch fault, memory access fault.
  */
void BusFault_Handler(void)
{

  while (1){}
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{

  while (1){}
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{

}


/**
  * @brief This function handles RCC global interrupt.
  */
void RCC_IRQHandler(void)
{

}

/**
  * @brief This function handles TIM1 Update and TIM16 global interrupt.
  */
void TIM1_UP_TIM16_IRQHandler(void)
{
#if PWM_ENABLE_UPDATE_INTERRUPT
  /* 先调用 HAL 公共处理，保证 TIM1 更新中断标志被正确清除 */
  TIM_HandleTypeDef *htim1 = (TIM_HandleTypeDef*)drv_pwm_get_timer_handle(PwmTimer0);
  if (htim1) {
    HAL_TIM_IRQHandler(htim1);
  }
  /* 分发 PWM 更新回调（与 TIM1 关联的 PWM 通道） */
  drv_pwm_dispatch_timer_update(TIM1);
#endif
}

/**
  * @brief This function handles TIM2 global interrupt.
  */
void TIM2_IRQHandler(void)
{
  // HAL_TIM_IRQHandler(&htim2);
}

/**
  * @brief This function handles TIM3 global interrupt.
  */
void TIM3_IRQHandler(void)
{
  // HAL_TIM_IRQHandler(&htim3);
}

/**
  * @brief This function handles TIM4 global interrupt.
  */
void TIM4_IRQHandler(void) {

    // HAL_TIM_IRQHandler(&htim4);
}

/**
  * @brief This function handles TIM5 global interrupt.
  */
void TIM5_IRQHandler(void)
{
  // HAL_TIM_IRQHandler(&htim5);
}

/**
  * @brief This function handles TIM5 global interrupt.
  */
void TIM6_DAC_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim6);
}

/**
  * @brief This function handles TIM7 global interrupt.
  */
void TIM7_DAC_IRQHandler(void) {
    HAL_TIM_IRQHandler(&htim_timer_countdown);
}

/**
 * @brief This function handles DMA1 channel2 global interrupt.
 * @note 用于POWER模块的ADC DMA传输完成中断
 */
void DMA1_Channel2_IRQHandler(void)
{
  
  // 获取POWER模块使用的ADC实例的DMA句柄（AdcTim1对应DMA1_Channel2）
  DMA_HandleTypeDef* hdma = drv_adc_tim_dma_get_dma_handle(AdcTim1);
  if (hdma) {
    // 调用HAL DMA中断处理函数
    HAL_DMA_IRQHandler(hdma);
  }
  
}

/**
 * @brief This function handles DMA1 channel1 global interrupt.
 * @note 用于BMS模块的ADC DMA传输完成中断
 */
void DMA1_Channel1_IRQHandler(void)
{  
  // 获取BMS模块使用的ADC实例的DMA句柄（AdcTim0对应DMA1_Channel1）
  DMA_HandleTypeDef* hdma = drv_adc_tim_dma_get_dma_handle(AdcTim0);
  if (hdma) {
    // 调用HAL DMA中断处理函数
    HAL_DMA_IRQHandler(hdma);
  }
}


 /**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM2 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{

  if (htim->Instance == TIM6){
      HAL_IncTick();
  }
  if (htim->Instance == TIM7) {
    drv_timer_countdown_irq_callback();
  }
}
/*---End of File----------------------------------------------------*/
