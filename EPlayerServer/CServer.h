#pragma once  // 防止头文件被多次包含
#include "Socket.h"  // 包含套接字相关类定义（如CSocketBase、Buffer等）
#include "Epoll.h"  // 包含epoll相关操作类定义（CEpoll）
#include "ThreadPool.h"  // 包含线程池类定义（CThreadPool）
#include "Process.h"  // 包含进程相关操作类定义（CProcess）

// 连接回调函数模板类，继承自函数基类CFunctionBase，用于封装带CSocketBase*参数的回调
template<typename _FUNCTION_, typename... _ARGS_>
class CConnectedFunction :public CFunctionBase
{
public:
    // 构造函数，使用完美转发绑定函数和参数到m_binder
    CConnectedFunction(_FUNCTION_ func, _ARGS_... args)
        :m_binder(std::forward<_FUNCTION_>(func), std::forward<_ARGS_>(args)...)
    {
    }
    virtual ~CConnectedFunction() {}  // 虚析构函数，确保正确释放派生类资源
    // 重写带CSocketBase*参数的函数调用运算符，调用绑定的函数
    virtual int operator()(CSocketBase* pClient) {
        return m_binder(pClient);
    }
    // 存储绑定的函数及参数（由std::bind返回的类型）
    typename std::_Bindres_helper<int, _FUNCTION_, _ARGS_...>::type m_binder;
};

// 接收数据回调函数模板类，继承自函数基类CFunctionBase，用于封装带CSocketBase*和Buffer参数的回调
template<typename _FUNCTION_, typename... _ARGS_>
class CReceivedFunction :public CFunctionBase
{
public:
    // 构造函数，使用完美转发绑定函数和参数到m_binder
    CReceivedFunction(_FUNCTION_ func, _ARGS_... args)
        :m_binder(std::forward<_FUNCTION_>(func), std::forward<_ARGS_>(args)...)
    {
    }
    virtual ~CReceivedFunction() {}  // 虚析构函数，确保正确释放派生类资源
    // 重写带CSocketBase*和Buffer参数的函数调用运算符，调用绑定的函数
    virtual int operator()(CSocketBase* pClient, const Buffer& data) {
        return m_binder(pClient, data);
    }
    // 存储绑定的函数及参数（由std::bind返回的类型）
    typename std::_Bindres_helper<int, _FUNCTION_, _ARGS_...>::type m_binder;
};

// 业务基类，定义业务处理的接口和回调设置
class CBusiness
{
public:
    // 构造函数，初始化回调指针为NULL
    CBusiness()
        :m_connectedcallback(NULL), m_recvcallback(NULL)
    {
    }
    // 纯虚函数，业务处理的核心接口，由派生类实现
    virtual int BusinessProcess(CProcess* proc) = 0;
    // 模板方法：设置连接回调函数，创建CConnectedFunction实例并赋值给回调指针
    template<typename _FUNCTION_, typename... _ARGS_>
    int setConnectedCallback(_FUNCTION_ func, _ARGS_... args) {
        m_connectedcallback = new CConnectedFunction< _FUNCTION_, _ARGS_...>(func, args...);
        if (m_connectedcallback == NULL)return -1;  // 内存分配失败返回-1
        return 0;  // 设置成功返回0
    }
    // 模板方法：设置接收数据回调函数，创建CReceivedFunction实例并赋值给回调指针
    template<typename _FUNCTION_, typename... _ARGS_>
    int setRecvCallback(_FUNCTION_ func, _ARGS_... args) {
        m_recvcallback = new CReceivedFunction< _FUNCTION_, _ARGS_...>(func, args...);
        if (m_recvcallback == NULL)return -1;  // 内存分配失败返回-1
        return 0;  // 设置成功返回0
    }
protected:
    CFunctionBase* m_connectedcallback;  // 连接事件回调函数指针
    CFunctionBase* m_recvcallback;  // 接收数据事件回调函数指针
};

// 服务器类，封装服务器的初始化、运行、关闭等核心功能
class CServer
{
public:
    CServer();  // 构造函数声明
    ~CServer() { Close(); }  // 析构函数，调用Close释放资源
    CServer(const CServer&) = delete;  // 禁用拷贝构造
    CServer& operator=(const CServer&) = delete;  // 禁用赋值运算符
public:
    // 初始化服务器：指定业务对象、IP和端口
    int Init(CBusiness* business, const Buffer& ip = "127.0.0.1", short port = 9999);
    int Run();  // 运行服务器
    int Close();  // 关闭服务器，释放资源
private:
    int ThreadFunc();  // 线程池中的工作线程函数，处理服务器事件
private:
    CThreadPool m_pool;  // 线程池，用于处理并发任务
    CSocketBase* m_server;  // 服务器监听套接字对象
    CEpoll m_epoll;  // epoll实例，用于IO多路复用
    CProcess m_process;  // 进程对象，用于进程间通信
    CBusiness* m_business;  // 业务模块指针（不需要当前类delete）
};