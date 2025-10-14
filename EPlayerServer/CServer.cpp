#include "CServer.h"
#include "Logger.h"

// 构造函数：初始化服务器套接字和业务处理对象指针为NULL
CServer::CServer()
{
    m_server = NULL;       // 服务器套接字指针初始化为NULL
    m_business = NULL;     // 业务处理对象指针初始化为NULL
}

// 初始化函数：完成服务器初始化工作，包括设置业务对象、创建子进程、初始化线程池、epoll和服务器套接字等
int CServer::Init(CBusiness* business, const Buffer& ip, short port)
{
    int ret = 0;                          // 用于存储各步骤的返回值，判断是否执行成功
    if (business == NULL)return -1;       // 若业务处理对象为空，返回-1表示参数错误
    m_business = business;                // 保存业务处理对象指针
    // 设置子进程入口函数为业务处理函数，并绑定相关参数
    ret = m_process.SetEntryFunction(&CBusiness::BusinessProcess, m_business, &m_process);
    if (ret != 0)return -2;               // 设置入口函数失败，返回-2
    ret = m_process.CreateSubProcess();   // 创建子进程
    if (ret != 0)return -3;               // 创建子进程失败，返回-3
    ret = m_pool.Start(2);                // 启动线程池，设置线程数量为2
    if (ret != 0)return -4;               // 线程池启动失败，返回-4
    ret = m_epoll.Create(2);              // 创建epoll实例，参数2可能为最大事件数
    if (ret != 0)return -5;               // epoll创建失败，返回-5
    m_server = new CSocket();             // 动态创建服务器套接字对象
    if (m_server == NULL)return -6;       // 套接字对象创建失败，返回-6
    // 初始化服务器套接字，指定IP、端口及属性（服务器模式、IP协议、地址复用）
    ret = m_server->Init(CSockParam(ip, port, SOCK_ISSERVER | SOCK_ISIP | SOCK_ISREUSE));
    if (ret != 0)return -7;               // 套接字初始化失败，返回-7
    // 将服务器套接字添加到epoll中，监听其事件
    ret = m_epoll.Add(*m_server, EpollData((void*)m_server));
    if (ret != 0)return -8;               // 添加到epoll失败，返回-8
    // 为线程池中的每个线程添加任务（服务器线程处理函数）
    for (size_t i = 0; i < m_pool.Size(); i++) {
        ret = m_pool.AddTask(&CServer::ThreadFunc, this);
        if (ret != 0)return -9;           // 添加任务失败，返回-9
    }
    return 0;                             // 初始化成功，返回0
}

// 运行函数：服务器主循环，保持运行状态直到服务器套接字被释放
int CServer::Run()
{
    while (m_server != NULL) {  // 只要服务器套接字存在，就持续运行
        usleep(10);             // 休眠10微秒，降低CPU占用
    }
    return 0;                   // 服务器退出，返回0
}

// 关闭函数：释放服务器所有资源，包括套接字、epoll、子进程和线程池
int CServer::Close()
{
    if (m_server) {                 // 若服务器套接字存在
        CSocketBase* sock = m_server;  // 暂存套接字指针
        m_server = NULL;               // 将服务器套接字指针置空
        m_epoll.Del(*sock);            // 从epoll中移除该套接字
        delete sock;                   // 释放套接字对象内存
    }
    m_epoll.Close();                // 关闭epoll实例
    m_process.SendFD(-1);           // 向子进程发送关闭信号（通过文件描述符）
    m_pool.Close();                 // 关闭线程池
    return 0;                       // 关闭成功，返回0
}

// 线程处理函数：epoll事件循环，处理客户端连接请求并转发给子进程处理
int CServer::ThreadFunc()
{
    TRACEI("epoll %d server %p", (int)m_epoll, m_server);  // 打印epoll描述符和服务器对象地址
    int ret = 0;                                           // 存储各操作返回值
    EPEvents events;                                       // 用于存放epoll等待到的事件

    // 只要epoll实例有效且服务器套接字存在，就持续处理事件
    while ((m_epoll != -1) && (m_server != NULL)) {
        // 等待epoll事件，超时时间500毫秒
        ssize_t size = m_epoll.WaitEvents(events, 500);
        if (size < 0)break;  // 等待事件出错，退出循环

        if (size > 0) {      // 有事件发生
            TRACEI("size=%d event %08X", size, events[0].events);  // 打印事件数量和首个事件类型

            // 遍历所有事件
            for (ssize_t i = 0; i < size; i++)
            {
                if (events[i].events & EPOLLERR) {  // 若发生错误事件
                    break;                          // 退出循环，停止处理事件
                }
                else if (events[i].events & EPOLLIN) {  // 若有可读事件（客户端连接请求）
                    if (m_server) {                     // 若服务器套接字存在
                        CSocketBase* pClient = NULL;    // 客户端套接字指针
                        // 接受客户端连接
                        ret = m_server->Link(&pClient);
                        if (ret != 0)continue;          // 接受连接失败，继续处理下一个事件

                        // 将客户端套接字发送给子进程处理
                        ret = m_process.SendSocket(*pClient, *pClient);
                        TRACEI("SendSocket %d", ret);   // 打印发送结果

                        int s = *pClient;               // 保存客户端套接字描述符
                        delete pClient;                 // 释放客户端套接字对象内存

                        if (ret != 0) {                 // 发送套接字失败
                            TRACEE("send client %d failed!", s);  // 打印错误信息
                            continue;                    // 继续处理下一个事件
                        }
                    }
                }
            }
        }
    }
    TRACEI("服务器终止");  // 打印线程结束信息
    return 0;             // 线程处理函数结束，返回0
}