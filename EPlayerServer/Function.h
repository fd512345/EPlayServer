#pragma once  // 防止头文件被重复包含
#include <unistd.h>  // 包含POSIX系统API头文件，提供系统调用功能
#include <sys/types.h>  // 包含基本系统数据类型定义
#include <functional>  // 包含C++11的函数对象和绑定器相关定义

class CSocketBase;  // 前向声明CSocketBase类，避免编译依赖
class Buffer;  // 前向声明Buffer类，避免编译依赖

// 函数基类，定义了函数对象的接口
class CFunctionBase
{
public:
	virtual ~CFunctionBase() {}  // 虚析构函数，确保派生类析构函数正确调用
	virtual int operator()() { return -1; }  // 无参函数调用运算符重载，默认返回-1
	virtual int operator()(CSocketBase*) { return -1; }  // 带CSocketBase*参数的函数调用运算符重载，默认返回-1
	virtual int operator()(CSocketBase*, const Buffer&) { return -1; }  // 带CSocketBase*和Buffer参数的函数调用运算符重载，默认返回-1
};

// 模板函数类，继承自CFunctionBase，用于包装各种函数及参数
template<typename _FUNCTION_, typename... _ARGS_>
class CFunction :public CFunctionBase
{
public:
	// 构造函数，使用完美转发接收函数和参数，并绑定到m_binder
	CFunction(_FUNCTION_ func, _ARGS_... args)
		:m_binder(std::forward<_FUNCTION_>(func), std::forward<_ARGS_>(args)...)
	{
	}
	virtual ~CFunction() {}  // 析构函数
	// 重写无参函数调用运算符，调用绑定的函数
	virtual int operator()() {
		return m_binder();
	}
	// 存储绑定的函数和参数的对象，类型由函数和参数类型推导
	typename std::_Bindres_helper<int, _FUNCTION_, _ARGS_...>::type m_binder;
};