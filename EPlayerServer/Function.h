#pragma once
#include <functional>  // 包含函数对象、绑定等相关功能
#include <unistd.h>  // 包含 Unix 系统相关函数，如系统调用等（在 Windows 环境可能不适用，会有波浪线提示）
#include <sys/types.h>  // 包含基本数据类型定义，如 pid_t 等

class CFunctionBase
{
public:
	virtual ~CFunctionBase() {}  // 虚析构函数，确保派生类对象通过基类指针删除时能正确调用析构函数
	virtual int operator()() = 0;  // 纯虚函数，要求派生类必须实现该函数
};

template<typename _FUNCTION_, typename... _ARGS_>
class CFunction :public CFunctionBase
{
public:
	CFunction(_FUNCTION_ func, _ARGS_... args) : m_binder(std::forward<_FUNCTION_>(func), std::forward<_ARGS_>(args)...) {} // 初始化成员 m_binder，通过完美转发传递 func 和 args 参数
	virtual ~CFunction() {}
	virtual int operator()() {
		return m_binder(); // 调用存储的可调用对象 m_binder，并返回其调用结果
	}
	// 定义一个成员变量 m_binder，其类型由 std::_Bindres_helper 辅助类确定，
	// 用于存储绑定了函数和参数的可调用对象
	typename std::_Bindres_helper<int, _FUNCTION_, _ARGS_...>::type m_binder;
};