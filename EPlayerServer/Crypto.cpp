#include "Crypto.h"       // 包含Crypto类的声明
#include <openssl/md5.h>  // 包含OpenSSL库中MD5相关的函数和结构体定义

// 功能：对输入的Buffer数据进行MD5哈希计算，并返回哈希结果的十六进制字符串形式
Buffer Crypto::MD5(const Buffer& text)
{
    Buffer result;               // 用于存储最终的MD5哈希结果（十六进制字符串）
    Buffer data(16);             // 用于存储MD5哈希计算得到的16字节原始二进制数据
    MD5_CTX md5;                 // MD5上下文结构体，用于保存哈希计算过程中的状态
    MD5_Init(&md5);              // 初始化MD5上下文
    MD5_Update(&md5, text, text.size());  // 将输入数据更新到MD5上下文，进行哈希计算
    MD5_Final(data, &md5);       // 完成MD5哈希计算，将16字节原始结果存入data
    char temp[3] = "";           // 临时缓冲区，用于存储单个字节转换后的两位十六进制字符串
    for (size_t i = 0; i < data.size(); i++)  // 遍历16字节原始数据
    {
        snprintf(temp, sizeof(temp), "%02x", data[i] & 0xFF);  // 将单个字节转换为两位十六进制字符串（小写）
        result += temp;          // 将转换后的十六进制字符串追加到结果中
    }
    return result;               // 返回最终的MD5哈希结果（32位十六进制字符串）
}