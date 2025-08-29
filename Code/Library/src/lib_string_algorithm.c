/**
  ******************************************************************************
  * @file:    lib_string_algorithm.c
  * @author:  hupengepng
  * @date:    
  * @email:   hupengpengHPP@outlook.com
  ******************************************************************************
  * @attention
  * 
  ******************************************************************************
  */
  
#include "lib_string_algorithm.h"

// ============================================================================
// 字符串基础操作函数实现
// ============================================================================

/**
 * @brief 安全的字符串复制
 */
size_t lib_string_safe_copy(char* dest, const char* src, size_t max_len) {
    if (!dest || !src || max_len == 0) {
        return 0;
    }
    
    size_t i = 0;
    while (i < max_len - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
    return i;
}

/**
 * @brief 安全的字符串连接
 */
size_t lib_string_safe_cat(char* dest, const char* src, size_t max_len) {
    if (!dest || !src || max_len == 0) {
        return 0;
    }
    
    size_t dest_len = strlen(dest);
    if (dest_len >= max_len) {
        return dest_len;
    }
    
    size_t copy_len = max_len - dest_len - 1;
    size_t src_len = strlen(src);
    if (src_len < copy_len) {
        copy_len = src_len;
    }
    
    memcpy(dest + dest_len, src, copy_len);
    dest[dest_len + copy_len] = '\0';
    return dest_len + copy_len;
}

/**
 * @brief 字符串反转
 */
char* lib_string_reverse(char* str) {
    if (!str) {
        return NULL;
    }
    
    size_t len = strlen(str);
    for (size_t i = 0; i < len / 2; i++) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
    }
    return str;
}

/**
 * @brief 字符串比较（忽略大小写）
 */
StringCompareResult_e lib_string_case_insensitive_compare(const char* str1, const char* str2) {
    if (!str1 || !str2) {
        return STR_CMP_EQUAL;
    }
    
    while (*str1 && *str2) {
        char c1 = tolower(*str1);
        char c2 = tolower(*str2);
        if (c1 < c2) return STR_CMP_LESS;
        if (c1 > c2) return STR_CMP_GREATER;
        str1++;
        str2++;
    }
    
    if (*str1 == '\0' && *str2 == '\0') {
        return STR_CMP_EQUAL;
    } else if (*str1 == '\0') {
        return STR_CMP_LESS;
    } else {
        return STR_CMP_GREATER;
    }
}

/**
 * @brief 字符串是否为空或只包含空白字符
 */
bool lib_string_is_empty_or_whitespace(const char* str) {
    if (!str) {
        return true;
    }
    
    while (*str) {
        if (!isspace(*str)) {
            return false;
        }
        str++;
    }
    return true;
}

/**
 * @brief 去除字符串首尾空白字符
 */
char* lib_string_trim(char* str) {
    if (!str) {
        return NULL;
    }
    
    // 去除右侧空白
    str = lib_string_trim_right(str);
    // 去除左侧空白
    return lib_string_trim_left(str);
}

/**
 * @brief 去除字符串左侧空白字符
 */
char* lib_string_trim_left(char* str) {
    if (!str) {
        return NULL;
    }
    
    while (isspace(*str)) {
        str++;
    }
    return str;
}

/**
 * @brief 去除字符串右侧空白字符
 */
char* lib_string_trim_right(char* str) {
    if (!str) {
        return NULL;
    }
    
    size_t len = strlen(str);
    while (len > 0 && isspace(str[len - 1])) {
        str[len - 1] = '\0';
        len--;
    }
    return str;
}

// ============================================================================
// 字符串查找和替换函数实现
// ============================================================================

/**
 * @brief 查找字符在字符串中的位置
 */
int lib_string_find_char(const char* str, char ch) {
    if (!str) {
        return -1;
    }
    
    const char* pos = strchr(str, ch);
    return pos ? (int)(pos - str) : -1;
}

/**
 * @brief 查找字符在字符串中的最后一个位置
 */
int lib_string_find_last_char(const char* str, char ch) {
    if (!str) {
        return -1;
    }
    
    const char* pos = strrchr(str, ch);
    return pos ? (int)(pos - str) : -1;
}

/**
 * @brief 查找子字符串
 */
int lib_string_find_substring(const char* str, const char* substr) {
    if (!str || !substr) {
        return -1;
    }
    
    const char* pos = strstr(str, substr);
    return pos ? (int)(pos - str) : -1;
}

/**
 * @brief 字符串替换
 */
int lib_string_replace(char* str, const char* old_str, const char* new_str, size_t max_len) {
    if (!str || !old_str || !new_str || max_len == 0) {
        return 0;
    }
    
    int count = 0;
    char* pos = str;
    size_t old_len = strlen(old_str);
    size_t new_len = strlen(new_str);
    
    while ((pos = strstr(pos, old_str)) != NULL) {
        if (strlen(str) + new_len - old_len >= max_len) {
            break;
        }
        
        memmove(pos + new_len, pos + old_len, strlen(pos + old_len) + 1);
        memcpy(pos, new_str, new_len);
        pos += new_len;
        count++;
    }
    
    return count;
}

/**
 * @brief 字符替换
 */
int lib_string_replace_char(char* str, char old_ch, char new_ch) {
    if (!str) {
        return 0;
    }
    
    int count = 0;
    for (char* p = str; *p; p++) {
        if (*p == old_ch) {
            *p = new_ch;
            count++;
        }
    }
    return count;
}

// ============================================================================
// 字符串分割和组合函数实现
// ============================================================================

/**
 * @brief 字符串分割
 */
uint8_t lib_string_split(const char* str, char delimiter, StringSplitResult_t* result) {
    if (!str || !result) {
        return 0;
    }
    
    result->count = 0;
    char* temp_str = strdup(str);
    if (!temp_str) {
        return 0;
    }
    
    char* token = strtok(temp_str, &delimiter);
    while (token && result->count < 32) {
        result->tokens[result->count] = strdup(token);
        result->count++;
        token = strtok(NULL, &delimiter);
    }
    
    free(temp_str);
    return result->count;
}

/**
 * @brief 字符串组合
 */
size_t lib_string_join(char* dest, const char** strings, uint8_t count, const char* separator, size_t max_len) {
    if (!dest || !strings || max_len == 0) {
        return 0;
    }
    
    size_t total_len = 0;
    size_t sep_len = separator ? strlen(separator) : 0;
    
    for (uint8_t i = 0; i < count; i++) {
        if (strings[i]) {
            size_t str_len = strlen(strings[i]);
            if (total_len + str_len >= max_len) {
                break;
            }
            
            if (i > 0 && separator) {
                if (total_len + sep_len >= max_len) {
                    break;
                }
                strcpy(dest + total_len, separator);
                total_len += sep_len;
            }
            
            strcpy(dest + total_len, strings[i]);
            total_len += str_len;
        }
    }
    
    return total_len;
}

// ============================================================================
// 字符串转换函数实现
// ============================================================================

/**
 * @brief 字符串转小写
 */
char* lib_string_to_lower(char* str) {
    if (!str) {
        return NULL;
    }
    
    for (char* p = str; *p; p++) {
        *p = tolower(*p);
    }
    return str;
}

/**
 * @brief 字符串转大写
 */
char* lib_string_to_upper(char* str) {
    if (!str) {
        return NULL;
    }
    
    for (char* p = str; *p; p++) {
        *p = toupper(*p);
    }
    return str;
}

/**
 * @brief 字符串首字母大写
 */
char* lib_string_capitalize(char* str) {
    if (!str || *str == '\0') {
        return str;
    }
    
    *str = toupper(*str);
    return str;
}

/**
 * @brief 字符串驼峰命名转下划线
 */
char* lib_string_camel_to_snake(char* str) {
    if (!str) {
        return NULL;
    }
    
    char* result = malloc(strlen(str) * 2 + 1);
    if (!result) {
        return NULL;
    }
    
    int j = 0;
    for (int i = 0; str[i]; i++) {
        if (isupper(str[i]) && i > 0) {
            result[j++] = '_';
        }
        result[j++] = tolower(str[i]);
    }
    result[j] = '\0';
    
    strcpy(str, result);
    free(result);
    return str;
}

/**
 * @brief 字符串下划线转驼峰命名
 */
char* lib_string_snake_to_camel(char* str) {
    if (!str) {
        return NULL;
    }
    
    bool next_upper = false;
    for (char* p = str; *p; p++) {
        if (*p == '_') {
            next_upper = true;
        } else {
            if (next_upper) {
                *p = toupper(*p);
                next_upper = false;
            }
        }
    }
    
    // 移除下划线
    char* write = str;
    for (char* read = str; *read; read++) {
        if (*read != '_') {
            *write = *read;
            write++;
        }
    }
    *write = '\0';
    
    return str;
}

// ============================================================================
// 数字字符串转换函数实现
// ============================================================================

/**
 * @brief 整数转字符串
 */
char* lib_string_int_to_string(int32_t num, char* str, uint8_t base) {
    if (!str) {
        return NULL;
    }
    
    if (base < 2 || base > 36) {
        base = 10;
    }
    
    bool negative = false;
    if (num < 0 && base == 10) {
        negative = true;
        num = -num;
    }
    
    int i = 0;
    if (num == 0) {
        str[i++] = '0';
    } else {
        while (num > 0) {
            int remainder = num % base;
            str[i++] = (remainder < 10) ? '0' + remainder : 'a' + remainder - 10;
            num /= base;
        }
    }
    
    if (negative) {
        str[i++] = '-';
    }
    
    str[i] = '\0';
    lib_string_reverse(str);
    return str;
}

/**
 * @brief 字符串转整数
 */
int32_t lib_string_string_to_int(const char* str, uint8_t base) {
    if (!str) {
        return 0;
    }
    
    return (int32_t)strtol(str, NULL, base);
}

/**
 * @brief 浮点数转字符串
 */
char* lib_string_float_to_string(float num, char* str, uint8_t precision) {
    if (!str) {
        return NULL;
    }
    
    sprintf(str, "%.*f", precision, num);
    return str;
}

/**
 * @brief 字符串转浮点数
 */
float lib_string_string_to_float(const char* str) {
    if (!str) {
        return 0.0f;
    }
    
    return (float)atof(str);
}

/**
 * @brief 十六进制字符串转字节数组
 */
uint8_t lib_string_hex_string_to_bytes(const char* hex_str, uint8_t* bytes, uint8_t max_bytes) {
    if (!hex_str || !bytes || max_bytes == 0) {
        return 0;
    }
    
    uint8_t count = 0;
    size_t len = strlen(hex_str);
    
    for (size_t i = 0; i < len && count < max_bytes; i += 2) {
        char hex_byte[3] = {hex_str[i], hex_str[i + 1], '\0'};
        bytes[count] = (uint8_t)strtol(hex_byte, NULL, 16);
        count++;
    }
    
    return count;
}

/**
 * @brief 字节数组转十六进制字符串
 */
char* lib_string_bytes_to_hex_string(const uint8_t* bytes, uint8_t len, char* hex_str) {
    if (!bytes || !hex_str || len == 0) {
        return NULL;
    }
    
    for (uint8_t i = 0; i < len; i++) {
        sprintf(hex_str + i * 2, "%02x", bytes[i]);
    }
    
    return hex_str;
}

// ============================================================================
// 字符串验证函数实现
// ============================================================================

/**
 * @brief 检查字符串是否为数字
 */
bool lib_string_is_numeric(const char* str) {
    if (!str || *str == '\0') {
        return false;
    }
    
    while (*str) {
        if (!isdigit(*str)) {
            return false;
        }
        str++;
    }
    return true;
}

/**
 * @brief 检查字符串是否为整数
 */
bool lib_string_is_integer(const char* str) {
    if (!str || *str == '\0') {
        return false;
    }
    
    // 处理符号
    if (*str == '+' || *str == '-') {
        str++;
    }
    
    // 检查是否为空
    if (*str == '\0') {
        return false;
    }
    
    while (*str) {
        if (!isdigit(*str)) {
            return false;
        }
        str++;
    }
    return true;
}

/**
 * @brief 检查字符串是否为浮点数
 */
bool lib_string_is_float(const char* str) {
    if (!str || *str == '\0') {
        return false;
    }
    
    // 处理符号
    if (*str == '+' || *str == '-') {
        str++;
    }
    
    bool has_digit = false;
    bool has_dot = false;
    
    while (*str) {
        if (isdigit(*str)) {
            has_digit = true;
        } else if (*str == '.' && !has_dot) {
            has_dot = true;
        } else {
            return false;
        }
        str++;
    }
    
    return has_digit;
}

/**
 * @brief 检查字符串是否为十六进制
 */
bool lib_string_is_hex(const char* str) {
    if (!str || *str == '\0') {
        return false;
    }
    
    // 处理0x前缀
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        str += 2;
    }
    
    if (*str == '\0') {
        return false;
    }
    
    while (*str) {
        if (!isxdigit(*str)) {
            return false;
        }
        str++;
    }
    return true;
}

/**
 * @brief 检查字符串是否为有效的邮箱格式
 */
bool lib_string_is_valid_email(const char* str) {
    if (!str || *str == '\0') {
        return false;
    }
    
    // 简单的邮箱格式检查
    bool has_at = false;
    bool has_dot = false;
    bool has_char_before_at = false;
    bool has_char_after_at = false;
    
    while (*str) {
        if (*str == '@') {
            if (has_at || !has_char_before_at) {
                return false;
            }
            has_at = true;
        } else if (*str == '.') {
            if (!has_at) {
                return false;
            }
            has_dot = true;
        } else if (isalnum(*str) || *str == '_' || *str == '-') {
            if (has_at) {
                has_char_after_at = true;
            } else {
                has_char_before_at = true;
            }
        } else {
            return false;
        }
        str++;
    }
    
    return has_at && has_dot && has_char_before_at && has_char_after_at;
}

/**
 * @brief 检查字符串是否为有效的IP地址
 */
bool lib_string_is_valid_ip(const char* str) {
    if (!str || *str == '\0') {
        return false;
    }
    
    int dots = 0;
    int numbers = 0;
    int current_num = 0;
    
    while (*str) {
        if (isdigit(*str)) {
            current_num = current_num * 10 + (*str - '0');
            if (current_num > 255) {
                return false;
            }
        } else if (*str == '.') {
            if (current_num < 0 || current_num > 255) {
                return false;
            }
            dots++;
            numbers++;
            current_num = 0;
        } else {
            return false;
        }
        str++;
    }
    
    // 处理最后一个数字
    if (current_num >= 0 && current_num <= 255) {
        numbers++;
    }
    
    return dots == 3 && numbers == 4;
}

// ============================================================================
// 字符串格式化函数实现
// ============================================================================

/**
 * @brief 安全的字符串格式化
 */
int lib_string_safe_format(char* dest, size_t max_len, const char* format, ...) {
    if (!dest || !format || max_len == 0) {
        return 0;
    }
    
    va_list args;
    va_start(args, format);
    int result = vsnprintf(dest, max_len, format, args);
    va_end(args);
    
    return result;
}

/**
 * @brief 字符串填充
 */
char* lib_string_pad(char* str, char ch, uint8_t width, bool align_left) {
    if (!str) {
        return NULL;
    }
    
    size_t len = strlen(str);
    if (len >= width) {
        return str;
    }
    
    size_t pad_len = width - len;
    
    if (align_left) {
        // 右填充
        for (size_t i = 0; i < pad_len; i++) {
            str[len + i] = ch;
        }
        str[width] = '\0';
    } else {
        // 左填充
        memmove(str + pad_len, str, len + 1);
        for (size_t i = 0; i < pad_len; i++) {
            str[i] = ch;
        }
    }
    
    return str;
} 