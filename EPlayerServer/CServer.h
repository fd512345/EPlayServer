#pragma once
#include "Socket.h"       // 包含套接字相关类定义
#include "Epoll.h"        // 包含epoll相关类定义
#include "ThreadPool.h"   // 包含线程池相关类定义
#include "Process.h"      // 包含进程相关类定义

// 继承自CFunctionBase的模板类，用于封装带客户端套接字参数的回调函数
template<typename _FUNCTION_, typename... _ARGS_>
class CConnectedFunction :public CFunctionBase
{
public:
    // 构造函数：绑定函数和参数
    CConnectedFunction(_FUNCTION_ func, _ARGS_... args)
        :m_binder(std::forward<_FUNCTION_>(func), std::forward<_ARGS_>(args)...)  // 完美转发参数绑定到函数
    {
    }
    virtual ~CConnectedFunction() {}  // 虚析构函数，确保子类正确析构
    // 重载()运算符：接收客户端套接字并调用绑定的函数
    virtual int operator()(CSocketBase* pClient) {
        return m_binder(pClient);  // 调用绑定的函数，传入客户端套接字参数
    }
    // 存储绑定的函数和参数
    typename std::_Bindres_helper<int, _FUNCTION_, _ARGS_...>::type m_binder;
};

// 继承自CFunctionBase的模板类，用于封装带客户端套接字和数据缓冲区参数的回调函数
template<typename _FUNCTION_, typename... _ARGS_>
class CReceivedFunction :public CFunctionBase
{
public:
    // 构造函数：绑定函数和参数
    CReceivedFunction(_FUNCTION_ func, _ARGS_... args)
        :m_binder(std::forward<_FUNCTION_>(func), std::forward<_ARGS_>(args)...)  // 完美转发参数绑定到函数
    {
    }
    virtual ~CReceivedFunction() {}  // 虚析构函数，确保子类正确析构
    // 重载()运算符：接收客户端套接字和数据缓冲区并调用绑定的函数
    virtual int operator()(CSocketBase* pClient, const Buffer& data) {
        return m_binder(pClient, data);  // 调用绑定的函数，传入客户端套接字和数据参数
    }
    // 存储绑定的函数和参数
    typename std::_Bindres_helper<int, _FUNCTION_, _ARGS_...>::type m_binder;
};

// 业务基类，用于定义服务器业务处理的回调接口
class CBusiness
{
public:
    // 构造函数：初始化回调函数指针为NULL
    CBusiness()
        :m_connectedcallback(NULL), m_recvcallback(NULL)  // 初始化连接回调和接收数据回调为NULL
    {
    }
    // 纯虚函数：业务处理入口，需子类实现
    virtual int BusinessProcess(CProcess* proc) = 0;
    // 模板函数：设置连接成功回调函数
    template<typename _FUNCTION_, typename... _ARGS_>
    int setConnectedCallback(_FUNCTION_ func, _ARGS_... args) {
        m_connectedcallback = new CConnectedFunction< _FUNCTION_, _ARGS_...>(func, args...);  // 创建连接回调对象
        if (m_connectedcallback == NULL)return -1;  // 内存分配失败返回-1
        return 0;  // 设置成功返回0
    }
    // 模板函数：设置接收数据回调函数
    template<typename _FUNCTION_, typename... _ARGS_>
    int setRecvCallback(_FUNCTION_ func, _ARGS_... args) {
        m_recvcallback = new CReceivedFunction< _FUNCTION_, _ARGS_...>(func, args...);  // 创建接收数据回调对象
        if (m_recvcallback == NULL)return -1;  // 内存分配失败返回-1
        return 0;  // 设置成功返回0
    }
protected:
    CFunctionBase* m_connectedcallback;  // 连接成功回调函数指针
    CFunctionBase* m_recvcallback;       // 接收数据回调函数指针
};

// 服务器类，封装服务器的初始化、运行、关闭等核心功能
class CServer
{
public:
    CServer();  // 构造函数声明
    ~CServer() { Close(); }  // 析构函数：调用Close释放资源
    CServer(const CServer&) = delete;  // 禁用拷贝构造函数
    CServer& operator=(const CServer&) = delete;  // 禁用赋值运算符
public:
    // 初始化服务器：设置业务对象、IP、端口等
    int Init(CBusiness* business, const Buffer& ip = "0.0.0.0", short port = 9999);
    // 运行服务器：启动主循环
    int Run();
    // 关闭服务器：释放所有资源
    int Close();
private:
    // 线程处理函数：处理epoll事件、客户端连接等
    int ThreadFunc();
private:
    CThreadPool m_pool;       // 线程池对象
    CSocketBase* m_server;    // 服务器套接字对象指针
    CEpoll m_epoll;           // epoll对象
    CProcess m_process;       // 进程对象
    CBusiness* m_business;    // 业务模块对象指针（不需要当前类delete）
};