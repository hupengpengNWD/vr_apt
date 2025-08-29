/**
  ******************************************************************************
  * @file:    lib_encoder.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "lib_encoder.h"

/**
 * @brief 配置编码器管理器
 * @param encoder_mgr 编码器管理器指针
 * @param config 配置结构体指针
 */
void lib_encoder_mgr_configure(st_encoder_manager_ptr encoder_mgr, 
                               const st_encoder_manager_config* config) {
    if (encoder_mgr == NULL || config == NULL) return;
    
    // 设置基本信息
    encoder_mgr->id = config->id;
    encoder_mgr->encoder_ptr = config->encoder_ptr;
    
    // 设置函数指针
    encoder_mgr->get_value = config->get_value;
    encoder_mgr->get_value_return = config->get_value_return;  // 添加缺失的函数指针赋值
    encoder_mgr->get_direction = config->get_direction;
    encoder_mgr->get_state = config->get_state;
    encoder_mgr->start = config->start;
    encoder_mgr->stop = config->stop;
    encoder_mgr->reset = config->reset;
    encoder_mgr->initialize = config->initialize;
    encoder_mgr->configure = config->configure;
    encoder_mgr->get_time = config->get_time;
    
    // 初始化数据
    encoder_mgr->last_encoder_value = 0;
    encoder_mgr->last_update_time = 0;
    encoder_mgr->current_direction = 0;
    encoder_mgr->current_state = 0;
    
    // 设置状态为已初始化
    encoder_mgr->state = ENCODER_MGR_STATE_INITIALIZED;
}

/**
 * @brief 启动编码器
 * @param encoder_mgr 编码器管理器指针
 * @param channel 通道
 * @return 操作结果
 */
bool lib_encoder_mgr_start_encoder(st_encoder_manager_ptr encoder_mgr, uint32_t channel) {
    if (encoder_mgr == NULL || encoder_mgr->start == NULL) {
        return false;
    }
    
    if (encoder_mgr->state != ENCODER_MGR_STATE_INITIALIZED && 
        encoder_mgr->state != ENCODER_MGR_STATE_STOPPED) {
        return false;
    }
    
    // 调用底层启动函数
    if (encoder_mgr->start(encoder_mgr->encoder_ptr, channel) == 0) {
        encoder_mgr->state = ENCODER_MGR_STATE_RUNNING;
        return true;
    }
    
    encoder_mgr->state = ENCODER_MGR_STATE_ERROR;
    return false;
}

/**
 * @brief 停止编码器
 * @param encoder_mgr 编码器管理器指针
 * @param channel 通道
 * @return 操作结果
 */
bool lib_encoder_mgr_stop_encoder(st_encoder_manager_ptr encoder_mgr, uint32_t channel) {
    if (encoder_mgr == NULL || encoder_mgr->stop == NULL) {
        return false;
    }
    
    if (encoder_mgr->state != ENCODER_MGR_STATE_RUNNING) {
        return false;
    }
    
    // 调用底层停止函数
    if (encoder_mgr->stop(encoder_mgr->encoder_ptr, channel) == 0) {
        encoder_mgr->state = ENCODER_MGR_STATE_STOPPED;
        return true;
    }
    
    encoder_mgr->state = ENCODER_MGR_STATE_ERROR;
    return false;
}

/**
 * @brief 重置编码器
 * @param encoder_mgr 编码器管理器指针
 * @return 操作结果
 */
bool lib_encoder_mgr_reset_encoder(st_encoder_manager_ptr encoder_mgr) {
    if (encoder_mgr == NULL || encoder_mgr->reset == NULL) {
        return false;
    }
    
    // 调用底层重置函数
    encoder_mgr->reset(encoder_mgr->encoder_ptr);
    
    // 重置管理器数据
    encoder_mgr->last_encoder_value = 0;
    encoder_mgr->last_update_time = 0;
    encoder_mgr->current_direction = 0;
    
    return true;
}

/**
 * @brief 更新编码器数据
 * @param encoder_mgr 编码器管理器指针
 * @return 操作结果
 */
bool lib_encoder_mgr_update_data(st_encoder_manager_ptr encoder_mgr) {
    if (encoder_mgr == NULL || encoder_mgr->get_value_return == NULL) {
        return false;
    }
    
    if (encoder_mgr->state != ENCODER_MGR_STATE_RUNNING) {
        return false;
    }
    
    // 使用 get_value_return 函数获取编码器值并更新内部状态
    if (encoder_mgr->get_value_return != NULL) {
        encoder_mgr->last_encoder_value = encoder_mgr->get_value_return(encoder_mgr->encoder_ptr);
    }
    
    // 获取其他状态信息
    if (encoder_mgr->get_direction != NULL) {
        encoder_mgr->current_direction = encoder_mgr->get_direction(encoder_mgr->encoder_ptr);
    }
    
    if (encoder_mgr->get_state != NULL) {
        encoder_mgr->current_state = encoder_mgr->get_state(encoder_mgr->encoder_ptr);
    }
    
    return true;
}

/**
 * @brief 获取编码器位置
 * @param encoder_mgr 编码器管理器指针
 * @return 位置值
 */
int32_t lib_encoder_mgr_get_position(st_encoder_manager_ptr encoder_mgr) {
    if (encoder_mgr == NULL || encoder_mgr->encoder_ptr == NULL) {
        return 0;
    }
    
    // 如果有get_value_return函数，直接调用获取最新值
    if (encoder_mgr->get_value_return != NULL) {
        return encoder_mgr->get_value_return(encoder_mgr->encoder_ptr);
    }
    
    // 否则返回缓存的值
    return encoder_mgr->last_encoder_value;
}



/**
 * @brief 获取编码器方向
 * @param encoder_mgr 编码器管理器指针
 * @return 方向值
 */
uint8_t lib_encoder_mgr_get_direction(st_encoder_manager_ptr encoder_mgr) {
    if (encoder_mgr == NULL) {
        return 0;
    }
    
    return encoder_mgr->current_direction;
}

/**
 * @brief 获取编码器状态
 * @param encoder_mgr 编码器管理器指针
 * @return 状态值
 */
uint8_t lib_encoder_mgr_get_state(st_encoder_manager_ptr encoder_mgr) {
    if (encoder_mgr == NULL) {
        return 0;
    }
    
    return encoder_mgr->current_state;
}

/**
 * @brief 检查编码器是否运行
 * @param encoder_mgr 编码器管理器指针
 * @return 是否运行
 */
bool lib_encoder_mgr_is_running(st_encoder_manager_ptr encoder_mgr) {
    if (encoder_mgr == NULL) {
        return false;
    }
    
    return (encoder_mgr->state == ENCODER_MGR_STATE_RUNNING);
}
