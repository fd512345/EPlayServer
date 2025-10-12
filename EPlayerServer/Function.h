#pragma once  // 防止头文件被多次包含
#include <unistd.h>  // 包含POSIX操作系统API头文件（如close、read等）
#include <sys/types.h>  // 包含系统数据类型定义（如pid_t、size_t等）
#include <functional>  // 包含C++11函数式编程相关工具（如std::bind、std::function等）

// 前置声明，避免循环依赖
class CSocketBase;  // 声明CSocketBase类，后续会用到该类指针
class Buffer;       // 声明Buffer类，后续会用到该类引用

// 函数基类，定义通用接口
class CFunctionBase
{
public:
    virtual ~CFunctionBase() {}  // 虚析构函数，确保派生类析构时正确释放资源
    virtual int operator()() { return -1; }  // 无参函数调用运算符重载（默认返回-1）
    virtual int operator()(CSocketBase*) { return -1; }  // 带CSocketBase*参数的函数调用运算符重载
    virtual int operator()(CSocketBase*, const Buffer&) { return -1; }  // 带CSocketBase*和Buffer参数的函数调用运算符重载
};

// 模板函数类，继承自CFunctionBase，用于封装各种函数及参数
template<typename _FUNCTION_, typename... _ARGS_>
class CFunction :public CFunctionBase
{
public:
    // 构造函数，使用std::forward完美转发函数和参数，绑定到m_binder
    CFunction(_FUNCTION_ func, _ARGS_... args)
        :m_binder(std::forward<_FUNCTION_>(func), std::forward<_ARGS_>(args)...)
    {
    }
    virtual ~CFunction() {}  // 虚析构函数，释放资源
    virtual int operator()() {  // 重写无参函数调用运算符，调用绑定的函数
        return m_binder();
    }
    // 存储绑定的函数及参数，类型由函数和参数推导（std::bind的返回类型）
    typename std::_Bindres_helper<int, _FUNCTION_, _ARGS_...>::type m_binder;
};