/**
  ******************************************************************************
  * @file:    lib_encoder.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#ifndef LIB_ENCODER_H
#define LIB_ENCODER_H

#ifdef __cplusplus
 extern "C" {
#endif

#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

// 编码器管理器状态
#define ENCODER_MGR_STATE_UNINITIALIZED    0    // 未初始化状态
#define ENCODER_MGR_STATE_INITIALIZED      1    // 已初始化状态
#define ENCODER_MGR_STATE_RUNNING          2    // 运行状态
#define ENCODER_MGR_STATE_STOPPED          3    // 停止状态
#define ENCODER_MGR_STATE_ERROR            4    // 错误状态

// 编码器管理器ID
#define ENCODER_MGR_0                      0
#define ENCODER_MGR_1                      1
#define ENCODER_MGR_2                      2
#define ENCODER_MGR_3                      3
#define ENCODER_MGR_SUM                    4

// 编码器操作函数指针类型定义（完全使用void*解耦，参考lib_uart_protocol）
typedef void (*EncoderGetValueFunc)(void* encoder_ptr);
typedef int32_t (*EncoderGetValueReturnFunc)(void* encoder_ptr);  // 返回编码器值的函数指针
typedef uint8_t (*EncoderGetDirectionFunc)(void* encoder_ptr);
typedef uint8_t (*EncoderGetStateFunc)(void* encoder_ptr);
typedef int (*EncoderStartFunc)(void* encoder_ptr, uint32_t channel);
typedef int (*EncoderStopFunc)(void* encoder_ptr, uint32_t channel);
typedef void (*EncoderResetFunc)(void* encoder_ptr);
typedef void (*EncoderInitializeFunc)(void* encoder_ptr);
typedef void (*EncoderConfigureFunc)(void* encoder_ptr);
typedef uint32_t (*EncoderGetTimeFunc)(void);  // 时间获取函数指针

// 编码器管理器结构体
typedef struct encoder_manager {
    uint8_t id;                                    // 管理器ID
    uint8_t state;                                 // 管理器状态
    void* encoder_ptr;                             // 编码器实例指针（使用void*解耦）
    
    // 编码器操作函数指针
    EncoderGetValueFunc get_value;                 // 获取编码器值（更新内部值）
    EncoderGetValueReturnFunc get_value_return;    // 获取编码器值（返回实际值）
    EncoderGetDirectionFunc get_direction;         // 获取方向
    EncoderGetStateFunc get_state;                 // 获取状态
    EncoderStartFunc start;                        // 启动编码器
    EncoderStopFunc stop;                          // 停止编码器
    EncoderResetFunc reset;                        // 重置编码器
    EncoderInitializeFunc initialize;              // 初始化编码器
    EncoderConfigureFunc configure;                // 配置编码器
    EncoderGetTimeFunc get_time;                   // 获取时间函数
    
    // 编码器数据缓存
    int32_t last_encoder_value;                    // 上次编码器值
    uint32_t last_update_time;                     // 上次更新时间
    uint8_t current_direction;                     // 当前方向
    uint8_t current_state;                         // 当前状态
} st_encoder_manager, *st_encoder_manager_ptr;

// 编码器管理器配置结构体
typedef struct {
    uint8_t id;                                    // 管理器ID
    void* encoder_ptr;                             // 编码器实例指针（使用void*解耦）
    EncoderGetValueFunc get_value;                 // 获取编码器值函数
    EncoderGetValueReturnFunc get_value_return;    // 获取编码器值（返回实际值）函数
    EncoderGetDirectionFunc get_direction;         // 获取方向函数
    EncoderGetStateFunc get_state;                 // 获取状态函数
    EncoderStartFunc start;                        // 启动编码器函数
    EncoderStopFunc stop;                          // 停止编码器函数
    EncoderResetFunc reset;                        // 重置编码器函数
    EncoderInitializeFunc initialize;              // 初始化编码器函数
    EncoderConfigureFunc configure;                // 配置编码器函数
    EncoderGetTimeFunc get_time;                   // 获取时间函数
} st_encoder_manager_config;

// 编码器管理器函数声明
void lib_encoder_mgr_configure(st_encoder_manager_ptr encoder_mgr, const st_encoder_manager_config* config);
bool lib_encoder_mgr_start_encoder(st_encoder_manager_ptr encoder_mgr, uint32_t channel);
bool lib_encoder_mgr_stop_encoder(st_encoder_manager_ptr encoder_mgr, uint32_t channel);
bool lib_encoder_mgr_reset_encoder(st_encoder_manager_ptr encoder_mgr);
bool lib_encoder_mgr_update_data(st_encoder_manager_ptr encoder_mgr);
int32_t lib_encoder_mgr_get_position(st_encoder_manager_ptr encoder_mgr);
uint8_t lib_encoder_mgr_get_direction(st_encoder_manager_ptr encoder_mgr);
uint8_t lib_encoder_mgr_get_state(st_encoder_manager_ptr encoder_mgr);
bool lib_encoder_mgr_is_running(st_encoder_manager_ptr encoder_mgr);

#ifdef __cplusplus
}
#endif

#endif /* LIB_ENCODER_H */
