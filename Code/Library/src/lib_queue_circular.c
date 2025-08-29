/**
  ******************************************************************************
  * @file:    lib_queue_circular.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */

#include "lib_queue_circular.h"

/**
  * @name     lib_queue_destroy
  * @brief    销毁队列
  * @param    queue: 队列指针
  * @return   None
  * @remark   释放队列资源
  */
void lib_queue_destroy(st_queue_ptr queue) {
    if (queue == NULL) {
        return;
    }
    
    QUEUE_API_LOCK(queue);
    // free(queue->buffer);  // 暂不释放，由用户管理
    QUEUE_API_UNLOCK(queue);
    QUEUE_API_DELETE_LOCK(queue);
}

/**
  * @name     lib_queue_used
  * @brief    获取队列中已使用的元素数量
  * @param    queue: 队列指针
  * @return   size_t: 已使用元素数量
  * @remark   线程安全
  */
size_t lib_queue_used(st_queue_ptr queue) {
    if (queue == NULL) {
        return 0;
    }
    
    QUEUE_API_LOCK(queue);
    size_t num_in_queue = QUEUE_USED_COUNT(queue);
    QUEUE_API_UNLOCK(queue);
    return num_in_queue;
}

/**
  * @name     lib_queue_surplus
  * @brief    获取队列中剩余空间
  * @param    queue: 队列指针
  * @return   size_t: 剩余空间数量
  * @remark   线程安全
  */
size_t lib_queue_surplus(st_queue_ptr queue) {
    if (queue == NULL) {
        return 0;
    }
    
    QUEUE_API_LOCK(queue);
    size_t left_num_in_queue = QUEUE_FREE_COUNT(queue);
    QUEUE_API_UNLOCK(queue);
    return left_num_in_queue;
}

/**
  * @name     lib_queue_capacity
  * @brief    获取队列容量
  * @param    queue: 队列指针
  * @return   size_t: 队列容量
  * @remark   容量 = 长度 - 1
  */
size_t lib_queue_capacity(st_queue_ptr queue) {
    return (queue == NULL) ? 0 : (queue->len - 1);
}

/**
  * @name     lib_queue_full
  * @brief    检查队列是否已满
  * @param    queue: 队列指针
  * @return   bool: true 已满, false 未满
  * @remark   
  */
bool lib_queue_full(st_queue_ptr queue) {
    if (queue == NULL) {
        return false;
    }
    return (lib_queue_used(queue) == (queue->len - 1));
}

/**
  * @name     lib_queue_empty
  * @brief    检查队列是否为空
  * @param    queue: 队列指针
  * @return   bool: true 为空, false 非空
  * @remark   
  */
bool lib_queue_empty(st_queue_ptr queue) {
    return (queue == NULL) ? false : (lib_queue_used(queue) == 0);
}

/**
  * @name     lib_queue_minimum
  * @brief    获取两个数中的较小值
  * @param    a: 第一个数
  * @param    b: 第二个数
  * @return   size_t: 较小值
  * @remark   内部函数
  */
static size_t lib_queue_minimum(size_t a, size_t b) {
    return (a < b) ? a : b;
}

/**
  * @name     lib_queue_copy
  * @brief    内存拷贝
  * @param    dst: 目标地址
  * @param    src: 源地址
  * @param    n: 拷贝字节数
  * @return   void*: 目标地址
  * @remark   内部函数，封装 memcpy
  */
static void* lib_queue_copy(void* dst, const void* src, size_t n) {
    return memcpy(dst, src, n);
}

/**
  * @name     lib_queue_put
  * @brief    向队列添加数据
  * @param    queue: 队列指针
  * @param    buf: 数据缓冲区
  * @param    num: 数据数量
  * @return   bool: true 成功, false 失败
  * @remark   支持批量添加，线程安全
  */
bool lib_queue_put(st_queue_ptr queue, void* buf, size_t num) {
    if ((queue == NULL) || (queue->buffer == NULL) || 
        (buf == NULL) || (num == 0)) {
        return false;
    }
    
    bool result = false;
    
    QUEUE_API_LOCK(queue);
    size_t left_num_in_queue = QUEUE_FREE_COUNT(queue);
    
    if (num <= left_num_in_queue) {
        /* 计算第一部分拷贝长度 */
        size_t temp_len = lib_queue_minimum((queue->len) - (queue->rear), num);
        
        /* 拷贝第一部分 */
        if (temp_len > 0) {
            lib_queue_copy((char*)(queue->buffer) + (queue->rear) * (queue->size), 
                          buf, temp_len * (queue->size));
        }
        
        /* 拷贝第二部分（如果需要） */
        if (num > temp_len) {
            lib_queue_copy((char*)(queue->buffer), 
                          (char*)buf + temp_len * (queue->size), 
                          (num - temp_len) * (queue->size));
        }
        
        queue->rear = (queue->rear + num) % (queue->len);
        result = true;
    }
    
    QUEUE_API_UNLOCK(queue);
    return result;
}

/**
  * @name     lib_queue_get
  * @brief    从队列获取数据
  * @param    queue: 队列指针
  * @param    buf: 数据缓冲区
  * @param    num: 数据数量
  * @return   bool: true 成功, false 失败
  * @remark   支持批量获取，线程安全
  */
bool lib_queue_get(st_queue_ptr queue, void* buf, size_t num) {
    if ((queue == NULL) || (queue->buffer == NULL) || 
        (buf == NULL) || (num == 0)) {
        return false;
    }
    
    bool result = false;
    
    QUEUE_API_LOCK(queue);
    size_t num_in_queue = QUEUE_USED_COUNT(queue);
    
    if (num <= num_in_queue) {
        /* 计算第一部分拷贝长度 */
        size_t temp_len = lib_queue_minimum((queue->len) - (queue->front), num);
        
        /* 拷贝第一部分 */
        if (temp_len > 0) {
            lib_queue_copy((char*)buf, 
                          (char*)(queue->buffer) + (queue->front) * (queue->size), 
                          temp_len * (queue->size));
        }
        
        /* 拷贝第二部分（如果需要） */
        if (num > temp_len) {
            lib_queue_copy((char*)buf + temp_len * (queue->size), 
                          queue->buffer, 
                          (num - temp_len) * (queue->size));
        }
        
        queue->front = (queue->front + num) % (queue->len);
        result = true;
    }
    
    QUEUE_API_UNLOCK(queue);
    return result;
}

/**
  * @name     lib_queue_peek
  * @brief    查看队列数据但不移除
  * @param    queue: 队列指针
  * @param    buf: 数据缓冲区
  * @param    num: 数据数量
  * @param    offset: 偏移量
  * @return   bool: true 成功, false 失败
  * @remark   线程安全
  */
bool lib_queue_peek(st_queue_ptr queue, void* buf, size_t num, size_t offset) {
    if ((queue == NULL) || (queue->buffer == NULL) || 
        (buf == NULL) || (num == 0)) {
        return false;
    }
    
    bool result = false;
    
    QUEUE_API_LOCK(queue);
    size_t num_in_queue = QUEUE_USED_COUNT(queue);
    
    if ((offset + num) <= num_in_queue) {
        size_t temp_front = (queue->front) + offset;
        size_t temp_len = lib_queue_minimum((queue->len) - temp_front, num);
        
        /* 拷贝第一部分 */
        if (temp_len > 0) {
            lib_queue_copy((char*)buf, 
                          (char*)(queue->buffer) + temp_front * (queue->size), 
                          temp_len * (queue->size));
        }
        
        /* 拷贝第二部分（如果需要） */
        if (num > temp_len) {
            lib_queue_copy((char*)buf + temp_len * (queue->size), 
                          queue->buffer, 
                          (num - temp_len) * (queue->size));
        }
        
        result = true;
    }
    
    QUEUE_API_UNLOCK(queue);
    return result;
}

/**
  * @name     lib_queue_clear
  * @brief    清除指定数量的队列元素
  * @param    queue: 队列指针
  * @param    num: 清除数量
  * @return   bool: true 成功, false 失败
  * @remark   线程安全
  */
bool lib_queue_clear(st_queue_ptr queue, size_t num) {
    if ((queue == NULL) || (num == 0)) {
        return false;
    }
    
    bool result = true;
    
    QUEUE_API_LOCK(queue);
    size_t num_in_queue = QUEUE_USED_COUNT(queue);
    
    if (num <= num_in_queue) {
        queue->front = (queue->front + num) % (queue->len);
    } else {
        result = false;
    }
    
    QUEUE_API_UNLOCK(queue);
    return result;
}

/**
  * @name     lib_queue_clears
  * @brief    清空整个队列
  * @param    queue: 队列指针
  * @return   bool: true 成功, false 失败
  * @remark   线程安全
  */
bool lib_queue_clears(st_queue_ptr queue) {
    if (queue == NULL) {
        return false;
    }
    
    QUEUE_API_LOCK(queue);
    queue->front = queue->rear;
    QUEUE_API_UNLOCK(queue);
    return true;
}

/**
  * @name     lib_queue_initialize
  * @brief    初始化队列结构体
  * @param    ptr: 队列指针
  * @param    queue_len: 队列长度
  * @param    item_size: 单个元素大小
  * @param    buffer: 缓冲区指针
  * @return   None
  * @remark   
  */
void lib_queue_initialize(st_queue_ptr ptr, size_t queue_len, 
                         size_t item_size, void* buffer) {
    ptr->size = item_size;
    ptr->len = queue_len;
    ptr->buffer = buffer;
    ptr->front = ptr->rear = 0;
}

/**
  * @name     lib_queue_configure
  * @brief    配置队列函数指针
  * @param    ptr: 队列指针
  * @return   None
  * @remark   设置所有函数指针
  */
void lib_queue_configure(st_queue_ptr ptr) {
    /* 初始化成员变量 */
    ptr->size = 0;
    ptr->len = 0;
    ptr->buffer = NULL;
    ptr->front = ptr->rear = 0;
    
    /* 设置状态查询函数 */
    ptr->used = lib_queue_used;
    ptr->surplus = lib_queue_surplus;
    ptr->capacity = lib_queue_capacity;
    ptr->full = lib_queue_full;
    ptr->empty = lib_queue_empty;
    
    /* 设置数据操作函数 */
    ptr->put = lib_queue_put;
    ptr->get = lib_queue_get;
    ptr->peek = lib_queue_peek;
    ptr->clear = lib_queue_clear;
    ptr->clears = lib_queue_clears;
    ptr->destroy = lib_queue_destroy;
}

/**
  * @name     lib_queue_create
  * @brief    创建队列实例
  * @param    ptr: 队列指针
  * @return   None
  * @remark   创建并配置队列实例
  */
void lib_queue_create(st_queue_ptr ptr) {
    ptr->configure = lib_queue_configure;
    ptr->initialize = lib_queue_initialize;
}
    
