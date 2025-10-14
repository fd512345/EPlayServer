#pragma once  // 防止头文件重复包含
#include "Epoll.h"  // 包含Epoll相关操作类头文件
#include "Thread.h"  // 包含线程类头文件
#include "Function.h"  // 包含函数包装类头文件
#include "Socket.h"  // 包含套接字相关类头文件

class CThreadPool  // 线程池类，管理线程和任务分发
{
public:
    // 功能：默认构造函数，初始化服务器指针和本地套接字路径
    CThreadPool() {
        m_server = NULL;  // 初始化服务器套接字指针为NULL
        timespec tp = { 0,0 };  // 时间结构体初始化
        clock_gettime(CLOCK_REALTIME, &tp);  // 获取当前实时时间
        char* buf = NULL;  // 临时字符串指针
        // 生成包含时间戳的本地套接字路径（秒和纳秒的后几位）
        asprintf(&buf, "%d.%d.sock", tp.tv_sec % 100000, tp.tv_nsec % 1000000);
        if (buf != NULL) {  // 若内存分配成功
            m_path = buf;  // 保存路径到m_path
            free(buf);  // 释放临时字符串内存
        }
        usleep(1);  // 休眠1微秒，避免时间戳重复
    }

    // 功能：析构函数，关闭线程池资源
    ~CThreadPool() {
        Close();  // 调用Close方法释放资源
    }

    CThreadPool(const CThreadPool&) = delete;  // 禁用拷贝构造函数
    CThreadPool& operator=(const CThreadPool&) = delete;  // 禁用赋值运算符

public:
    // 功能：启动线程池，参数count为线程数量
    int Start(unsigned count) {
        int ret = 0;  // 返回值变量
        if (m_server != NULL)return -1;  // 若服务器已初始化，返回-1
        if (m_path.size() == 0)return -2;  // 若套接字路径为空，返回-2
        m_server = new CSocket();  // 创建服务器套接字对象
        if (m_server == NULL)return -3;  // 若创建失败，返回-3
        // 初始化服务器套接字为本地服务器模式
        ret = m_server->Init(CSockParam(m_path, SOCK_ISSERVER));
        if (ret != 0)return -4;  // 初始化失败，返回-4
        ret = m_epoll.Create(count);  // 创建Epoll实例，参数为最大事件数
        if (ret != 0)return -5;  // Epoll创建失败，返回-5
        // 将服务器套接字添加到Epoll监控，事件类型默认
        ret = m_epoll.Add(*m_server, EpollData((void*)m_server));
        if (ret != 0)return -6;  // 添加失败，返回-6
        m_threads.resize(count);  // 调整线程容器大小为count
        for (unsigned i = 0; i < count; i++) {  // 循环创建线程
            // 创建线程，绑定任务分发函数和当前对象指针
            m_threads[i] = new CThread(&CThreadPool::TaskDispatch, this);
            if (m_threads[i] == NULL)return -7;  // 线程创建失败，返回-7
            ret = m_threads[i]->Start();  // 启动线程
            if (ret != 0)return -8;  // 线程启动失败，返回-8
        }
        return 0;  // 成功返回0
    }

    // 功能：关闭线程池，释放所有资源
    void Close() {
        m_epoll.Close();  // 关闭Epoll实例
        if (m_server) {  // 若服务器套接字存在
            CSocketBase* p = m_server;  // 临时保存指针
            m_server = NULL;  // 重置服务器指针为NULL
            delete p;  // 释放服务器套接字对象
        }
        for (auto thread : m_threads)  // 遍历所有线程
        {
            if (thread)delete thread;  // 释放线程对象
        }
        m_threads.clear();  // 清空线程容器
        unlink(m_path);  // 删除本地套接字文件
    }

    // 功能：向线程池添加任务，参数为函数和其参数
    template<typename _FUNCTION_, typename... _ARGS_>
    int AddTask(_FUNCTION_ func, _ARGS_... args) {
        static thread_local CSocket client;  // 线程局部存储的客户端套接字
        int ret = 0;  // 返回值变量
        if (client == -1) {  // 若客户端套接字未初始化（无效）
            // 初始化客户端套接字，连接到线程池的本地套接字
            ret = client.Init(CSockParam(m_path, 0));
            if (ret != 0)return -1;  // 初始化失败，返回-1
            ret = client.Link();  // 建立连接
            if (ret != 0)return -2;  // 连接失败，返回-2
        }
        // 创建函数对象包装任务函数和参数
        CFunctionBase* base = new CFunction< _FUNCTION_, _ARGS_...>(func, args...);
        if (base == NULL)return -3;  // 创建失败，返回-3
        Buffer data(sizeof(base));  // 创建缓冲区，大小为函数指针大小
        memcpy(data, &base, sizeof(base));  // 将函数指针复制到缓冲区
        ret = client.Send(data);  // 发送任务数据到线程池
        if (ret != 0) {  // 发送失败
            delete base;  // 释放函数对象
            return -4;  // 返回-4
        }
        return 0;  // 成功返回0
    }

    // 功能：返回线程池中的线程数量
    size_t Size()const { return m_threads.size(); }

private:
    // 功能：任务分发函数，线程执行的入口函数，处理客户端连接和任务
    int TaskDispatch() {
        while (m_epoll != -1) {  // 当Epoll实例有效时循环
            EPEvents events;  // 事件容器
            int ret = 0;  // 返回值变量
            ssize_t esize = m_epoll.WaitEvents(events);  // 等待Epoll事件
            if (esize > 0) {  // 若有事件发生
                for (ssize_t i = 0; i < esize; i++) {  // 遍历所有事件
                    if (events[i].events & EPOLLIN) {  // 若为读事件
                        CSocketBase* pClient = NULL;  // 客户端套接字指针
                        if (events[i].data.ptr == m_server) {  // 若为服务器套接字的事件（新连接）
                            ret = m_server->Link(&pClient);  // 接受新连接
                            if (ret != 0)continue;  // 接受失败，继续下一个事件
                            // 将新客户端添加到Epoll监控
                            ret = m_epoll.Add(*pClient, EpollData((void*)pClient));
                            if (ret != 0) {  // 添加失败
                                delete pClient;  // 释放客户端对象
                                continue;  // 继续下一个事件
                            }
                        }
                        else {  // 若为客户端套接字的事件（任务数据）
                            pClient = (CSocketBase*)events[i].data.ptr;  // 获取客户端指针
                            if (pClient) {  // 若客户端指针有效
                                CFunctionBase* base = NULL;  // 函数对象指针
                                Buffer data(sizeof(base));  // 缓冲区，用于接收函数指针
                                ret = pClient->Recv(data);  // 接收数据
                                if (ret <= 0) {  // 接收失败或连接关闭
                                    m_epoll.Del(*pClient);  // 从Epoll中移除客户端
                                    delete pClient;  // 释放客户端对象
                                    continue;  // 继续下一个事件
                                }
                                // 从缓冲区复制函数指针
                                memcpy(&base, (char*)data, sizeof(base));
                                if (base != NULL) {  // 若函数对象有效
                                    (*base)();  // 执行任务
                                    delete base;  // 释放函数对象
                                }
                            }
                        }
                    }
                }
            }
        }
        return 0;  // 退出循环，返回0
    }

private:
    CEpoll m_epoll;  // Epoll实例，用于I/O多路复用
    std::vector<CThread*> m_threads;  // 线程容器，存储所有工作线程
    CSocketBase* m_server;  // 服务器套接字，用于接收任务
    Buffer m_path;  // 本地套接字文件路径
};