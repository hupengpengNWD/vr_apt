/**
  ******************************************************************************
  * @file:    lib_string_algorithm.h
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */
  
#ifndef LIB_STRING_ALGORITHM_H
#define LIB_STRING_ALGORITHM_H

#ifdef __cplusplus
 extern "C" {
#endif
     
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>  
#include <math.h>	

// ============================================================================
// 基础宏定义
// ============================================================================

#define SECOND_OF_DAY   86400
#define BYTE_TO_BIN "%c %c %c %c %c %c %c %c"
#define TO_BINARY(byte)  \
  (byte & 0x80 ? '1' : '0'), \
  (byte & 0x40 ? '1' : '0'), \
  (byte & 0x20 ? '1' : '0'), \
  (byte & 0x10 ? '1' : '0'), \
  (byte & 0x08 ? '1' : '0'), \
  (byte & 0x04 ? '1' : '0'), \
  (byte & 0x02 ? '1' : '0'), \
  (byte & 0x01 ? '1' : '0')

// 位操作宏
#define CSTD_SETBIT(x,y)  x|=(1<<y)  	      /* 置1 */
#define CSTD_CLRBIT(x,y)  x&=~(1<<y)		    /* 清0 */
#define CSTD_REVBIT(x,y)  x^=(1<<y)			    /* 取反 */
#define CSTD_GETBIT(x,y)  ((x) >> (y)&1)		/* 取值 */

// 数学运算宏
#define CSTD_MAX(a, b)		((a) > (b) ? (a) : (b))
#define CSTD_MIN(a, b)		((a) > (b) ? (b) : (a))
#define CSTD_ABS(a, b)		(((a) > (b)) ? ((a) - (b)) : ((b) - (a)))
#define CSTD_SIZE(n)      (sizeof(n)/sizeof(n[0]))

// 错误处理宏
#define CSTD_ERRR(conf, ret)     do                \
																	{                \
																			if (conf)    \
																			{            \
																					ret;     \
																			}            \
																	} while(0) 

// ============================================================================
// 数据类型定义
// ============================================================================

// 字符串比较结果枚举
typedef enum
{
    STR_CMP_EQUAL = 0,      // 相等
    STR_CMP_LESS = -1,      // 小于
    STR_CMP_GREATER = 1     // 大于
} StringCompareResult_e;

// 字符串分割结果结构
typedef struct {
    char* tokens[32];       // 最多32个分割结果
    uint8_t count;          // 实际分割数量
} StringSplitResult_t;

// ============================================================================
// 字符串基础操作函数
// ============================================================================

/**
 * @brief 安全的字符串复制
 * @param dest 目标字符串
 * @param src 源字符串
 * @param max_len 最大复制长度
 * @return 复制的字符数
 */
size_t lib_string_safe_copy(char* dest, const char* src, size_t max_len);

/**
 * @brief 安全的字符串连接
 * @param dest 目标字符串
 * @param src 源字符串
 * @param max_len 目标字符串最大长度
 * @return 连接后的字符串长度
 */
size_t lib_string_safe_cat(char* dest, const char* src, size_t max_len);

/**
 * @brief 字符串反转
 * @param str 要反转的字符串
 * @return 反转后的字符串指针
 */
char* lib_string_reverse(char* str);

/**
 * @brief 字符串比较（忽略大小写）
 * @param str1 字符串1
 * @param str2 字符串2
 * @return 比较结果
 */
StringCompareResult_e lib_string_case_insensitive_compare(const char* str1, const char* str2);

/**
 * @brief 字符串是否为空或只包含空白字符
 * @param str 要检查的字符串
 * @return true: 空或空白, false: 非空
 */
bool lib_string_is_empty_or_whitespace(const char* str);

/**
 * @brief 去除字符串首尾空白字符
 * @param str 要处理的字符串
 * @return 处理后的字符串指针
 */
char* lib_string_trim(char* str);

/**
 * @brief 去除字符串左侧空白字符
 * @param str 要处理的字符串
 * @return 处理后的字符串指针
 */
char* lib_string_trim_left(char* str);

/**
 * @brief 去除字符串右侧空白字符
 * @param str 要处理的字符串
 * @return 处理后的字符串指针
 */
char* lib_string_trim_right(char* str);

// ============================================================================
// 字符串查找和替换函数
// ============================================================================

/**
 * @brief 查找字符在字符串中的位置
 * @param str 要搜索的字符串
 * @param ch 要查找的字符
 * @return 字符位置，未找到返回-1
 */
int lib_string_find_char(const char* str, char ch);

/**
 * @brief 查找字符在字符串中的最后一个位置
 * @param str 要搜索的字符串
 * @param ch 要查找的字符
 * @return 字符位置，未找到返回-1
 */
int lib_string_find_last_char(const char* str, char ch);

/**
 * @brief 查找子字符串
 * @param str 要搜索的字符串
 * @param substr 要查找的子字符串
 * @return 子字符串位置，未找到返回-1
 */
int lib_string_find_substring(const char* str, const char* substr);

/**
 * @brief 字符串替换
 * @param str 要处理的字符串
 * @param old_str 要替换的字符串
 * @param new_str 新的字符串
 * @param max_len 字符串最大长度
 * @return 替换次数
 */
int lib_string_replace(char* str, const char* old_str, const char* new_str, size_t max_len);

/**
 * @brief 字符替换
 * @param str 要处理的字符串
 * @param old_ch 要替换的字符
 * @param new_ch 新的字符
 * @return 替换次数
 */
int lib_string_replace_char(char* str, char old_ch, char new_ch);

// ============================================================================
// 字符串分割和组合函数
// ============================================================================

/**
 * @brief 字符串分割
 * @param str 要分割的字符串
 * @param delimiter 分隔符
 * @param result 分割结果
 * @return 分割后的子字符串数量
 */
uint8_t lib_string_split(const char* str, char delimiter, StringSplitResult_t* result);

/**
 * @brief 字符串组合
 * @param dest 目标字符串
 * @param strings 字符串数组
 * @param count 字符串数量
 * @param separator 分隔符
 * @param max_len 目标字符串最大长度
 * @return 组合后的字符串长度
 */
size_t lib_string_join(char* dest, const char** strings, uint8_t count, const char* separator, size_t max_len);

// ============================================================================
// 字符串转换函数
// ============================================================================

/**
 * @brief 字符串转小写
 * @param str 要转换的字符串
 * @return 转换后的字符串指针
 */
char* lib_string_to_lower(char* str);

/**
 * @brief 字符串转大写
 * @param str 要转换的字符串
 * @return 转换后的字符串指针
 */
char* lib_string_to_upper(char* str);

/**
 * @brief 字符串首字母大写
 * @param str 要转换的字符串
 * @return 转换后的字符串指针
 */
char* lib_string_capitalize(char* str);

/**
 * @brief 字符串驼峰命名转下划线
 * @param str 要转换的字符串
 * @return 转换后的字符串指针
 */
char* lib_string_camel_to_snake(char* str);

/**
 * @brief 字符串下划线转驼峰命名
 * @param str 要转换的字符串
 * @return 转换后的字符串指针
 */
char* lib_string_snake_to_camel(char* str);

// ============================================================================
// 数字字符串转换函数
// ============================================================================

/**
 * @brief 整数转字符串
 * @param num 要转换的整数
 * @param str 目标字符串
 * @param base 进制（2, 8, 10, 16）
 * @return 转换后的字符串指针
 */
char* lib_string_int_to_string(int32_t num, char* str, uint8_t base);

/**
 * @brief 字符串转整数
 * @param str 要转换的字符串
 * @param base 进制（2, 8, 10, 16）
 * @return 转换后的整数
 */
int32_t lib_string_string_to_int(const char* str, uint8_t base);

/**
 * @brief 浮点数转字符串
 * @param num 要转换的浮点数
 * @param str 目标字符串
 * @param precision 精度
 * @return 转换后的字符串指针
 */
char* lib_string_float_to_string(float num, char* str, uint8_t precision);

/**
 * @brief 字符串转浮点数
 * @param str 要转换的字符串
 * @return 转换后的浮点数
 */
float lib_string_string_to_float(const char* str);

/**
 * @brief 十六进制字符串转字节数组
 * @param hex_str 十六进制字符串
 * @param bytes 目标字节数组
 * @param max_bytes 最大字节数
 * @return 转换的字节数
 */
uint8_t lib_string_hex_string_to_bytes(const char* hex_str, uint8_t* bytes, uint8_t max_bytes);

/**
 * @brief 字节数组转十六进制字符串
 * @param bytes 源字节数组
 * @param len 字节数
 * @param hex_str 目标十六进制字符串
 * @return 转换后的字符串指针
 */
char* lib_string_bytes_to_hex_string(const uint8_t* bytes, uint8_t len, char* hex_str);

// ============================================================================
// 字符串验证函数
// ============================================================================

/**
 * @brief 检查字符串是否为数字
 * @param str 要检查的字符串
 * @return true: 是数字, false: 不是数字
 */
bool lib_string_is_numeric(const char* str);

/**
 * @brief 检查字符串是否为整数
 * @param str 要检查的字符串
 * @return true: 是整数, false: 不是整数
 */
bool lib_string_is_integer(const char* str);

/**
 * @brief 检查字符串是否为浮点数
 * @param str 要检查的字符串
 * @return true: 是浮点数, false: 不是浮点数
 */
bool lib_string_is_float(const char* str);

/**
 * @brief 检查字符串是否为十六进制
 * @param str 要检查的字符串
 * @return true: 是十六进制, false: 不是十六进制
 */
bool lib_string_is_hex(const char* str);

/**
 * @brief 检查字符串是否为有效的邮箱格式
 * @param str 要检查的字符串
 * @return true: 是有效邮箱, false: 不是有效邮箱
 */
bool lib_string_is_valid_email(const char* str);

/**
 * @brief 检查字符串是否为有效的IP地址
 * @param str 要检查的字符串
 * @return true: 是有效IP, false: 不是有效IP
 */
bool lib_string_is_valid_ip(const char* str);

// ============================================================================
// 字符串格式化函数
// ============================================================================

/**
 * @brief 安全的字符串格式化
 * @param dest 目标字符串
 * @param max_len 最大长度
 * @param format 格式化字符串
 * @param ... 可变参数
 * @return 格式化后的字符串长度
 */
int lib_string_safe_format(char* dest, size_t max_len, const char* format, ...);

/**
 * @brief 字符串填充
 * @param str 要填充的字符串
 * @param ch 填充字符
 * @param width 总宽度
 * @param align_left 是否左对齐
 * @return 填充后的字符串指针
 */
char* lib_string_pad(char* str, char ch, uint8_t width, bool align_left);

#ifdef __cplusplus
}
#endif

#endif /* LIB_STRING_ALGORITHM_H */ 
