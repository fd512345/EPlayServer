#pragma once  // 防止头文件重复包含
#include "Function.h"  // 包含函数封装相关头文件
#include <memory.h>  // 包含内存操作函数（如memset）
#include <sys/socket.h>  // 包含套接字相关系统调用（如socketpair、sendmsg等）
#include <sys/stat.h>  // 包含文件状态相关定义
#include <fcntl.h>  // 包含文件控制相关函数（如fcntl）
#include <signal.h>  // 包含信号相关函数（如signal）

class CProcess
{
public:
    CProcess() {
        m_func = NULL;  // 初始化函数指针为空
        memset(pipes, 0, sizeof(pipes));  // 初始化套接字对数组为0
    }
    ~CProcess() {
        if (m_func != NULL) {  // 如果函数指针不为空
            delete m_func;  // 释放函数对象内存
            m_func = NULL;  // 重置指针为空
        }
    }

    // 模板方法：设置子进程入口函数及参数
    template<typename _FUNCTION_, typename... _ARGS_>
    int SetEntryFunction(_FUNCTION_ func, _ARGS_... args)
    {
        m_func = new CFunction<_FUNCTION_, _ARGS_...>(func, args...);  // 创建函数对象并绑定函数与参数
        return 0;  // 返回成功
    }

    // 创建子进程
    int CreateSubProcess() {
        if (m_func == NULL)return -1;  // 若入口函数未设置，返回错误
        int ret = socketpair(AF_LOCAL, SOCK_STREAM, 0, pipes);  // 创建本地套接字对，用于进程间通信
        if (ret == -1)return -2;  // 套接字对创建失败，返回错误
        pid_t pid = fork();  // 创建子进程
        if (pid == -1)return -3;  // fork失败，返回错误
        if (pid == 0) {  // 子进程逻辑
            close(pipes[1]);  // 子进程关闭写端（只需要读端）
            pipes[1] = 0;  // 重置写端描述符为0
            ret = (*m_func)();  // 执行入口函数
            exit(0);  // 子进程执行完毕后退出
        }
        // 父进程逻辑
        close(pipes[0]);  // 父进程关闭读端（只需要写端）
        pipes[0] = 0;  // 重置读端描述符为0
        m_pid = pid;  // 保存子进程PID
        return 0;  // 返回成功
    }

    // 向子进程发送文件描述符
    int SendFD(int fd) {
        struct msghdr msg;  // 消息头部结构
        iovec iov[2];  // I/O向量，用于存储普通数据
        char buf[2][10] = { "edoyun","jueding" };  // 普通数据缓冲区
        iov[0].iov_base = buf[0];  // 第一个I/O向量指向第一个缓冲区
        iov[0].iov_len = sizeof(buf[0]);  // 第一个缓冲区长度
        iov[1].iov_base = buf[1];  // 第二个I/O向量指向第二个缓冲区
        iov[1].iov_len = sizeof(buf[1]);  // 第二个缓冲区长度
        msg.msg_iov = iov;  // 绑定I/O向量到消息
        msg.msg_iovlen = 2;  // I/O向量数量

        // 分配控制消息内存（用于传递文件描述符）
        cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));
        if (cmsg == NULL)return -1;  // 内存分配失败，返回错误
        cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 控制消息长度
        cmsg->cmsg_level = SOL_SOCKET;  // 控制消息级别（套接字层）
        cmsg->cmsg_type = SCM_RIGHTS;  // 控制消息类型（传递文件描述符）
        *(int*)CMSG_DATA(cmsg) = fd;  // 将文件描述符存入控制消息数据区
        msg.msg_control = cmsg;  // 绑定控制消息到消息
        msg.msg_controllen = cmsg->cmsg_len;  // 控制消息长度

        ssize_t ret = sendmsg(pipes[1], &msg, 0);  // 通过套接字发送消息
        free(cmsg);  // 释放控制消息内存
        if (ret == -1) {  // 发送失败
            return -2;  // 返回错误
        }
        return 0;  // 返回成功
    }

    // 从父进程接收文件描述符
    int RecvFD(int& fd)
    {
        msghdr msg;  // 消息头部结构
        iovec iov[2];  // I/O向量，用于接收普通数据
        char buf[][10] = { "","" };  // 普通数据接收缓冲区
        iov[0].iov_base = buf[0];  // 第一个I/O向量指向第一个缓冲区
        iov[0].iov_len = sizeof(buf[0]);  // 第一个缓冲区长度
        iov[1].iov_base = buf[1];  // 第二个I/O向量指向第二个缓冲区
        iov[1].iov_len = sizeof(buf[1]);  // 第二个缓冲区长度
        msg.msg_iov = iov;  // 绑定I/O向量到消息
        msg.msg_iovlen = 2;  // I/O向量数量

        // 分配控制消息内存（用于接收文件描述符）
        cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));
        if (cmsg == NULL)return -1;  // 内存分配失败，返回错误
        cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 控制消息长度
        cmsg->cmsg_level = SOL_SOCKET;  // 控制消息级别（套接字层）
        cmsg->cmsg_type = SCM_RIGHTS;  // 控制消息类型（传递文件描述符）
        msg.msg_control = cmsg;  // 绑定控制消息到消息
        msg.msg_controllen = CMSG_LEN(sizeof(int));  // 控制消息长度
        ssize_t ret = recvmsg(pipes[0], &msg, 0);  // 通过套接字接收消息
        if (ret == -1) {  // 接收失败
            free(cmsg);  // 释放控制消息内存
            return -2;  // 返回错误
        }
        fd = *(int*)CMSG_DATA(cmsg);  // 从控制消息中提取文件描述符
        free(cmsg);  // 释放控制消息内存
        return 0;  // 返回成功
    }

    // 向子进程发送套接字及地址信息
    int SendSocket(int fd, const sockaddr_in* addrin) {
        struct msghdr msg;  // 消息头部结构
        iovec iov[2];  // I/O向量，用于存储普通数据（包含地址信息）
        char buf[2][10] = { "edoyun","jueding" };  // 辅助数据缓冲区
        iov[0].iov_base = (void*)addrin;  // 第一个I/O向量指向地址信息
        iov[0].iov_len = sizeof(sockaddr_in);  // 地址信息长度
        iov[1].iov_base = buf[1];  // 第二个I/O向量指向辅助数据
        iov[1].iov_len = sizeof(buf[1]);  // 辅助数据长度
        msg.msg_iov = iov;  // 绑定I/O向量到消息
        msg.msg_iovlen = 2;  // I/O向量数量

        // 分配控制消息内存（用于传递套接字描述符）
        cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));
        if (cmsg == NULL)return -1;  // 内存分配失败，返回错误
        cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 控制消息长度
        cmsg->cmsg_level = SOL_SOCKET;  // 控制消息级别（套接字层）
        cmsg->cmsg_type = SCM_RIGHTS;  // 控制消息类型（传递文件描述符）
        *(int*)CMSG_DATA(cmsg) = fd;  // 将套接字描述符存入控制消息数据区
        msg.msg_control = cmsg;  // 绑定控制消息到消息
        msg.msg_controllen = cmsg->cmsg_len;  // 控制消息长度

        ssize_t ret = sendmsg(pipes[1], &msg, 0);  // 通过套接字发送消息
        free(cmsg);  // 释放控制消息内存
        if (ret == -1) {  // 发送失败
            return -2;  // 返回错误
        }
        return 0;  // 返回成功
    }

    // 从父进程接收套接字及地址信息
    int RecvSocket(int& fd, sockaddr_in* addrin)
    {
        msghdr msg;  // 消息头部结构
        iovec iov[2];  // I/O向量，用于接收普通数据（包含地址信息）
        char buf[][10] = { "","" };  // 辅助数据接收缓冲区
        iov[0].iov_base = addrin;  // 第一个I/O向量指向地址信息缓冲区
        iov[0].iov_len = sizeof(sockaddr_in);  // 地址信息长度
        iov[1].iov_base = buf[1];  // 第二个I/O向量指向辅助数据缓冲区
        iov[1].iov_len = sizeof(buf[1]);  // 辅助数据长度
        msg.msg_iov = iov;  // 绑定I/O向量到消息
        msg.msg_iovlen = 2;  // I/O向量数量

        // 分配控制消息内存（用于接收套接字描述符）
        cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));
        if (cmsg == NULL)return -1;  // 内存分配失败，返回错误
        cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 控制消息长度
        cmsg->cmsg_level = SOL_SOCKET;  // 控制消息级别（套接字层）
        cmsg->cmsg_type = SCM_RIGHTS;  // 控制消息类型（传递文件描述符）
        msg.msg_control = cmsg;  // 绑定控制消息到消息
        msg.msg_controllen = CMSG_LEN(sizeof(int));  // 控制消息长度
        ssize_t ret = recvmsg(pipes[0], &msg, 0);  // 通过套接字接收消息
        if (ret == -1) {  // 接收失败
            free(cmsg);  // 释放控制消息内存
            return -2;  // 返回错误
        }
        fd = *(int*)CMSG_DATA(cmsg);  // 从控制消息中提取套接字描述符
        free(cmsg);  // 释放控制消息内存
        return 0;  // 返回成功
    }

    // 将当前进程切换为守护进程
    static int SwitchDeamon() {
        pid_t ret = fork();  // 第一次fork：脱离终端
        if (ret == -1)return -1;  // fork失败，返回错误
        if (ret > 0)exit(0);  // 父进程退出，子进程成为孤儿进程
        // 子进程逻辑（第一阶段）
        ret = setsid();  // 创建新会话，子进程成为会话首进程
        if (ret == -1)return -2;  // 创建会话失败，返回错误
        ret = fork();  // 第二次fork：避免会话首进程获取终端
        if (ret == -1)return -3;  // fork失败，返回错误
        if (ret > 0)exit(0);  // 第一阶段子进程退出，第二阶段子进程不再是会话首进程
        // 守护进程逻辑
        for (int i = 0; i < 3; i++) close(i);  // 关闭标准输入、输出、错误流
        umask(0);  // 重置文件权限掩码
        signal(SIGCHLD, SIG_IGN);  // 忽略子进程退出信号（避免僵尸进程）
        return 0;  // 返回成功
    }

private:
    CFunctionBase* m_func;  // 子进程入口函数对象指针
    pid_t m_pid;  // 子进程PID
    int pipes[2];  // 本地套接字对（用于进程间通信）
};