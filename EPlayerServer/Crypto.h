#pragma once  // 防止头文件被重复包含
#include "Public.h"  // 包含公共头文件，提供通用定义（如Buffer类等）

// 加密工具类，提供加密相关的静态方法
class Crypto
{
public:
    // 功能：对输入的Buffer类型数据进行MD5哈希计算，并返回计算结果（Buffer类型）
    static Buffer MD5(const Buffer& text);  // 声明MD5哈希计算的静态成员函数，参数为待加密的Buffer数据
};