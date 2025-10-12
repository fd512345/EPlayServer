#pragma once  // 防止头文件重复包含
#include "Thread.h"  // 包含线程相关类定义
#include "Epoll.h"  // 包含Epoll相关操作类定义
#include "Socket.h"  // 包含套接字相关类定义
#include <list>  // 包含链表容器定义
#include <sys/timeb.h>  // 包含ftime函数相关定义（用于获取毫秒级时间）
#include <stdarg.h>  // 包含可变参数相关宏定义
#include <sstream>  // 包含字符串流相关定义
#include <sys/stat.h>  // 包含文件状态相关函数（如mkdir、access）

enum LogLevel {  // 日志级别枚举
    LOG_INFO,    // 信息级日志
    LOG_DEBUG,   // 调试级日志
    LOG_WARNING, // 警告级日志
    LOG_ERROR,   // 错误级日志
    LOG_FATAL    // 致命级日志
};

class LogInfo {  // 日志信息封装类
public:
    // 构造函数：处理格式化字符串日志（带可变参数）
    LogInfo(
        const char* file, int line, const char* func,
        pid_t pid, pthread_t tid, int level,
        const char* fmt, ...);
    // 构造函数：处理流式日志（无初始格式化字符串）
    LogInfo(
        const char* file, int line, const char* func,
        pid_t pid, pthread_t tid, int level);

    // 构造函数：处理内存 dump 日志（数据指针+大小）
    LogInfo(const char* file, int line, const char* func,
        pid_t pid, pthread_t tid, int level,
        void* pData, size_t nSize);

    ~LogInfo();  // 析构函数
    operator Buffer()const {  // 重载Buffer转换运算符，用于获取日志内容
        return m_buf;
    }
    // 重载<<运算符，支持流式日志输出
    template<typename T>
    LogInfo& operator<<(const T& data) {
        std::stringstream stream;  // 创建字符串流
        stream << data;  // 将数据写入流
        m_buf += stream.str().c_str();  // 将流内容追加到日志缓冲区
        return *this;  // 返回当前对象，支持链式调用
    }
private:
    bool bAuto;  // 自动模式标记（默认false，格式化日志为true）
    Buffer m_buf;  // 日志内容缓冲区（继承自std::string）
};

class CLoggerServer  // 日志服务器类
{
public:
    // 构造函数：初始化线程、服务器套接字，设置日志文件路径
    CLoggerServer() :
        m_thread(&CLoggerServer::ThreadFunc, this)  // 绑定线程函数
    {
        m_server = NULL;  // 初始化服务器套接字指针为空
        char curpath[256] = "";  // 当前工作目录缓冲区
        getcwd(curpath, sizeof(curpath));  // 获取当前工作目录
        m_path = curpath;  // 拼接日志文件路径（当前目录/log/时间戳.log）
        m_path += "/log/" + GetTimeStr() + ".log";
        printf("%s(%d):[%s]path=%s\n", __FILE__, __LINE__, __FUNCTION__, (char*)m_path);  // 打印日志路径
    }
    ~CLoggerServer() {  // 析构函数：关闭日志服务器
        Close();
    }
public:
    CLoggerServer(const CLoggerServer&) = delete;  // 禁用拷贝构造
    CLoggerServer& operator=(const CLoggerServer&) = delete;  // 禁用赋值运算符
public:
    // 启动日志服务器
    int Start() {
        if (m_server != NULL)return -1;  // 若已启动，返回错误
        // 检查log目录是否存在，不存在则创建
        if (access("log", W_OK | R_OK) != 0) {
            mkdir("log", S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH);  // 创建日志目录，设置权限
        }
        m_file = fopen(m_path, "w+");  // 打开日志文件（读写模式，创建新文件）
        if (m_file == NULL)return -2;  // 文件打开失败，返回错误
        int ret = m_epoll.Create(1);  // 创建Epoll实例，最大监听1个事件
        if (ret != 0)return -3;  // Epoll创建失败，返回错误
        m_server = new CSocket();  // 创建服务器套接字对象
        if (m_server == NULL) {  // 内存分配失败
            Close();  // 释放已分配资源
            return -4;
        }
        // 初始化服务器套接字（本地套接字，服务器模式）
        ret = m_server->Init(CSockParam("./log/server.sock", (int)SOCK_ISSERVER));
        if (ret != 0) {  // 初始化失败
            Close();  // 释放资源
            return -5;
        }
        // 将服务器套接字添加到Epoll，监听读事件和错误事件
        ret = m_epoll.Add(*m_server, EpollData((void*)m_server), EPOLLIN | EPOLLERR);
        if (ret != 0) {  // 添加失败
            Close();  // 释放资源
            return -6;
        }
        ret = m_thread.Start();  // 启动工作线程
        if (ret != 0) {  // 线程启动失败
            printf("%s(%d):<%s> pid=%d errno:%d msg:%s ret:%d\n",
                __FILE__, __LINE__, __FUNCTION__, getpid(), errno, strerror(errno), ret);
            Close();  // 释放资源
            return -7;
        }
        return 0;  // 启动成功
    }
    // 关闭日志服务器
    int Close() {
        if (m_server != NULL) {  // 释放服务器套接字
            CSocketBase* p = m_server;
            m_server = NULL;
            delete p;
        }
        m_epoll.Close();  // 关闭Epoll实例
        m_thread.Stop();  // 停止工作线程
        return 0;
    }
    // 发送日志到服务器（供客户端线程调用）
    static void Trace(const LogInfo& info) {
        int ret = 0;
        static thread_local CSocket client;  // 线程局部存储的客户端套接字（每个线程一个）
        if (client == -1) {  // 若客户端套接字未初始化
            // 初始化客户端套接字（连接到本地日志服务器套接字）
            ret = client.Init(CSockParam("./log/server.sock", 0));
            if (ret != 0) {  // 初始化失败
#ifdef _DEBUG
                printf("%s(%d):[%s]ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);
#endif
                return;
            }
            printf("%s(%d):[%s]ret=%d client=%d\n", __FILE__, __LINE__, __FUNCTION__, ret, (int)client);
            ret = client.Link();  // 建立连接
            printf("%s(%d):[%s]ret=%d client=%d\n", __FILE__, __LINE__, __FUNCTION__, ret, (int)client);
            if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 连接失败打印错误
        }
        ret = client.Send(info);  // 发送日志数据
        printf("%s(%d):[%s]ret=%d client=%d\n", __FILE__, __LINE__, __FUNCTION__, ret, (int)client);
    }
    // 获取当前时间字符串（格式：年-月-日_时-分-秒.毫秒）
    static Buffer GetTimeStr() {
        Buffer result(128);  // 时间字符串缓冲区
        timeb tmb;  // 用于获取毫秒级时间
        ftime(&tmb);  // 获取当前时间
        tm* pTm = localtime(&tmb.time);  // 转换为本地时间
        // 格式化时间字符串
        int nSize = snprintf(result, result.size(),
            "%04d-%02d-%02d_%02d-%02d-%02d.%03d",
            pTm->tm_year + 1900, pTm->tm_mon + 1, pTm->tm_mday,  // 年月日
            pTm->tm_hour, pTm->tm_min, pTm->tm_sec,  // 时分秒
            tmb.millitm  // 毫秒
        );
        result.resize(nSize);  // 调整缓冲区大小为实际长度
        return result;
    }
private:
    // 工作线程函数：处理客户端连接和日志接收
    int ThreadFunc() {
        printf("%s(%d):[%s] %d\n", __FILE__, __LINE__, __FUNCTION__, m_thread.isValid());  // 打印线程有效性
        printf("%s(%d):[%s] %d\n", __FILE__, __LINE__, __FUNCTION__, (int)m_epoll);  // 打印Epoll描述符
        printf("%s(%d):[%s] %p\n", __FILE__, __LINE__, __FUNCTION__, m_server);  // 打印服务器套接字指针
        EPEvents events;  // 存储Epoll事件
        std::map<int, CSocketBase*> mapClients;  // 客户端套接字映射（描述符到对象指针）
        // 循环处理事件，直到线程停止、Epoll关闭或服务器套接字为空
        while (m_thread.isValid() && (m_epoll != -1) && (m_server != NULL)) {
            ssize_t ret = m_epoll.WaitEvents(events, 1);  // 等待事件（超时1毫秒）
            if (ret < 0)break;  // 等待失败，退出循环
            if (ret > 0) {  // 有事件发生
                ssize_t i = 0;
                for (; i < ret; i++) {  // 遍历所有事件
                    if (events[i].events & EPOLLERR) {  // 错误事件
                        break;  // 退出循环
                    }
                    else if (events[i].events & EPOLLIN) {  // 读事件
                        if (events[i].data.ptr == m_server) {  // 服务器套接字的读事件（新连接）
                            CSocketBase* pClient = NULL;
                            int r = m_server->Link(&pClient);  // 接受客户端连接
                            printf("%s(%d):[%s]ret=%d \n", __FILE__, __LINE__, __FUNCTION__, r);
                            if (r < 0) continue;  // 接受失败，继续下一个事件
                            // 将客户端套接字添加到Epoll，监听读事件和错误事件
                            r = m_epoll.Add(*pClient, EpollData((void*)pClient), EPOLLIN | EPOLLERR);
                            printf("%s(%d):[%s]ret=%d \n", __FILE__, __LINE__, __FUNCTION__, r);
                            if (r < 0) {  // 添加失败
                                delete pClient;  // 释放客户端套接字
                                continue;
                            }
                            // 更新客户端映射表
                            auto it = mapClients.find(*pClient);
                            if (it != mapClients.end()) {  // 若已存在该描述符
                                if (it->second)delete it->second;  // 释放旧对象
                            }
                            mapClients[*pClient] = pClient;  // 存储新客户端
                            printf("%s(%d):[%s]ret=%d \n", __FILE__, __LINE__, __FUNCTION__, r);
                        }
                        else {  // 客户端套接字的读事件（接收日志）
                            printf("%s(%d):[%s]ptr=%p \n", __FILE__, __LINE__, __FUNCTION__, events[i].data.ptr);
                            CSocketBase* pClient = (CSocketBase*)events[i].data.ptr;  // 获取客户端对象
                            if (pClient != NULL) {
                                Buffer data(1024 * 1024);  // 日志数据缓冲区（1MB）
                                int r = pClient->Recv(data);  // 接收日志数据
                                if (r <= 0) {  // 接收失败或连接关闭
                                    mapClients[*pClient] = NULL;  // 标记客户端为无效
                                    delete pClient;  // 释放客户端对象
                                }
                                else {  // 接收成功
                                    printf("%s(%d):[%s]data=%s \n", __FILE__, __LINE__, __FUNCTION__, (char*)data);
                                    WriteLog(data);  // 写入日志到文件
                                }
                                printf("%s(%d):[%s]ret=%d \n", __FILE__, __LINE__, __FUNCTION__, r);
                            }
                        }
                    }
                }
                if (i != ret) {  // 处理事件时发生错误
                    break;  // 退出循环
                }
            }
        }
        // 释放所有客户端资源
        for (auto it = mapClients.begin(); it != mapClients.end(); it++) {
            if (it->second) {
                delete it->second;
            }
        }
        mapClients.clear();  // 清空客户端映射表
        return 0;
    }
    // 将日志写入文件
    void WriteLog(const Buffer& data) {
        if (m_file != NULL) {  // 若文件已打开
            FILE* pFile = m_file;
            fwrite((char*)data, 1, data.size(), pFile);  // 写入日志数据
            fflush(pFile);  // 刷新缓冲区，确保数据写入磁盘
#ifdef _DEBUG
            printf("%s", (char*)data);  // 调试模式下打印日志到控制台
#endif
        }
    }
private:
    CThread m_thread;  // 工作线程（处理客户端连接和日志接收）
    CEpoll m_epoll;  // Epoll实例（用于I/O多路复用）
    CSocketBase* m_server;  // 服务器套接字（监听客户端连接）
    Buffer m_path;  // 日志文件路径
    FILE* m_file;  // 日志文件句柄
};

// 日志宏定义（简化日志调用）
#ifndef TRACE
// 格式化日志宏（带可变参数）
#define TRACEI(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_INFO, __VA_ARGS__))
#define TRACED(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_DEBUG, __VA_ARGS__))
#define TRACEW(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_WARNING, __VA_ARGS__))
#define TRACEE(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_ERROR, __VA_ARGS__))
#define TRACEF(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_FATAL, __VA_ARGS__))

// 流式日志宏（支持<<运算符拼接）
#define LOGI LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_INFO)
#define LOGD LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_DEBUG)
#define LOGW LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_WARNING)
#define LOGE LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_ERROR)
#define LOGF LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_FATAL)

// 内存Dump日志宏（打印内存数据的十六进制和ASCII表示）
#define DUMPI(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_INFO, data, size))
#define DUMPD(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_DEBUG, data, size))
#define DUMPW(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_WARNING, data, size))  // 原代码此处有语法错误，已修正
#define DUMPE(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_ERROR, data, size))  // 原代码此处有语法错误，已修正
#define DUMPF(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_FATAL, data, size))  // 原代码此处有语法错误，已修正
#endif