#pragma once  // 防止头文件被重复包含
#include <string>  // 包含标准字符串库头文件
#include <string.h>  // 包含字符串操作函数头文件（如memcpy）

// 功能：继承自std::string的缓冲区类，提供多种构造方式和类型转换，方便数据存储与操作
class Buffer :public std::string
{
public:
	Buffer() :std::string() {}  // 默认构造函数，调用父类std::string的默认构造函数
	Buffer(size_t size) :std::string() { resize(size); }  // 构造指定大小的缓冲区，初始化为空字符串后调整大小
	Buffer(const std::string& str) :std::string(str) {}  // 从std::string对象构造缓冲区，调用父类拷贝构造函数
	Buffer(const char* str) :std::string(str) {}  // 从C风格字符串构造缓冲区，调用父类对应构造函数
	Buffer(const char* str, size_t length)  // 从指定长度的C风格字符串片段构造缓冲区
		:std::string() {
		resize(length);  // 调整缓冲区大小为指定长度
		memcpy((char*)c_str(), str, length);  // 将字符串片段复制到缓冲区
	}
	Buffer(const char* begin, const char* end) :std::string() {  // 从字符指针范围[begin, end)构造缓冲区
		long int len = end - begin;  // 计算字符范围的长度
		if (len > 0) {  // 确保长度为正数
			resize(len);  // 调整缓冲区大小为计算出的长度
			memcpy((char*)c_str(), begin, len);  // 将范围内的字符复制到缓冲区
		}
	}
	operator void* () { return (char*)c_str(); }  // 转换为void*类型，返回缓冲区数据的起始地址
	operator char* () { return (char*)c_str(); }  // 转换为char*类型，返回缓冲区数据的起始地址（非const）
	operator unsigned char* () { return (unsigned char*)c_str(); }  // 转换为unsigned char*类型，返回缓冲区数据起始地址
	operator char* () const { return (char*)c_str(); }  // 转换为char*类型，返回缓冲区数据的起始地址（const版本）
	operator const char* () const { return c_str(); }  // 转换为const char*类型，返回缓冲区数据的起始地址
	operator const void* () const { return c_str(); }  // 转换为const void*类型，返回缓冲区数据的起始地址
};