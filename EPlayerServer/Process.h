#pragma once  // 防止头文件重复包含
#include "Function.h"  // 包含函数相关基类头文件
#include <memory.h>  // 包含内存操作函数头文件（如memset）
#include <sys/socket.h>  // 包含套接字操作相关函数头文件
#include <sys/stat.h>  // 包含文件状态相关函数头文件
#include <fcntl.h>  // 包含文件控制相关函数头文件（如fcntl）
#include <signal.h>  // 包含信号处理相关函数头文件

class CProcess
{
public:
	CProcess() {  // 构造函数
		m_func = NULL;  // 初始化函数指针为NULL
		memset(pipes, 0, sizeof(pipes));  // 初始化管道数组为0
	}
	~CProcess() {  // 析构函数
		if (m_func != NULL) {  // 如果函数指针不为NULL
			delete m_func;  // 释放函数对象内存
			m_func = NULL;  // 重置函数指针为NULL
		}
	}

	// 功能：设置子进程的入口函数，通过模板参数接收函数及参数并封装为CFunction对象
	template<typename _FUNCTION_, typename... _ARGS_>
	int SetEntryFunction(_FUNCTION_ func, _ARGS_... args)
	{
		m_func = new CFunction<_FUNCTION_, _ARGS_...>(func, args...);  // 创建CFunction对象存储函数及参数
		return 0;  // 返回成功
	}

	// 功能：创建子进程，通过socketpair创建进程间通信管道，子进程执行入口函数
	int CreateSubProcess() {
		if (m_func == NULL)return -1;  // 若入口函数未设置，返回错误
		int ret = socketpair(AF_LOCAL, SOCK_STREAM, 0, pipes);  // 创建本地套接字对作为进程间管道
		if (ret == -1)return -2;  // 管道创建失败，返回错误
		pid_t pid = fork();  // 创建子进程
		if (pid == -1)return -3;  // 进程创建失败，返回错误
		if (pid == 0) {  // 子进程逻辑
			close(pipes[1]);  // 子进程关闭写端管道
			pipes[1] = 0;  // 重置写端管道描述符为0
			ret = (*m_func)();  // 执行入口函数
			exit(0);  // 子进程执行完毕后退出
		}
		// 父进程逻辑
		close(pipes[0]);  // 父进程关闭读端管道
		pipes[0] = 0;  // 重置读端管道描述符为0
		m_pid = pid;  // 记录子进程ID
		return 0;  // 返回成功
	}

	// 功能：通过进程间管道发送文件描述符（借助控制消息）
	int SendFD(int fd) {//发送文件描述符
		struct msghdr msg;  // 消息头结构
		iovec iov[2];  // I/O向量数组，用于存储普通数据
		char buf[2][10] = { "edoyun","jueding" };  // 普通数据缓冲区
		iov[0].iov_base = buf[0];  // 设置第一个I/O向量的基地址
		iov[0].iov_len = sizeof(buf[0]);  // 设置第一个I/O向量的长度
		iov[1].iov_base = buf[1];  // 设置第二个I/O向量的基地址
		iov[1].iov_len = sizeof(buf[1]);  // 设置第二个I/O向量的长度
		msg.msg_iov = iov;  // 关联I/O向量到消息头
		msg.msg_iovlen = 2;  // 设置I/O向量数量

		// 分配控制消息内存，用于存储文件描述符
		cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));  // 分配控制消息结构内存
		if (cmsg == NULL)return -1;  // 内存分配失败，返回错误
		cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 设置控制消息长度
		cmsg->cmsg_level = SOL_SOCKET;  // 控制消息级别为套接字层
		cmsg->cmsg_type = SCM_RIGHTS;  // 控制消息类型为传递文件描述符
		*(int*)CMSG_DATA(cmsg) = fd;  // 将文件描述符存入控制消息数据区
		msg.msg_control = cmsg;  // 关联控制消息到消息头
		msg.msg_controllen = cmsg->cmsg_len;  // 设置控制消息长度

		ssize_t ret = sendmsg(pipes[1], &msg, 0);  // 通过管道写端发送消息
		free(cmsg);  // 释放控制消息内存
		if (ret == -1) {  // 发送失败
			return -2;  // 返回错误
		}
		return 0;  // 返回成功
	}

	// 功能：通过进程间管道接收文件描述符（从控制消息中提取）
	int RecvFD(int& fd)
	{
		msghdr msg;  // 消息头结构
		iovec iov[2];  // I/O向量数组，用于接收普通数据
		char buf[][10] = { "","" };  // 普通数据接收缓冲区
		iov[0].iov_base = buf[0];  // 设置第一个I/O向量的基地址
		iov[0].iov_len = sizeof(buf[0]);  // 设置第一个I/O向量的长度
		iov[1].iov_base = buf[1];  // 设置第二个I/O向量的基地址
		iov[1].iov_len = sizeof(buf[1]);  // 设置第二个I/O向量的长度
		msg.msg_iov = iov;  // 关联I/O向量到消息头
		msg.msg_iovlen = 2;  // 设置I/O向量数量

		cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));  // 分配控制消息结构内存
		if (cmsg == NULL)return -1;  // 内存分配失败，返回错误
		cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 设置控制消息长度
		cmsg->cmsg_level = SOL_SOCKET;  // 控制消息级别为套接字层
		cmsg->cmsg_type = SCM_RIGHTS;  // 控制消息类型为传递文件描述符
		msg.msg_control = cmsg;  // 关联控制消息到消息头
		msg.msg_controllen = CMSG_LEN(sizeof(int));  // 设置控制消息长度
		ssize_t ret = recvmsg(pipes[0], &msg, 0);  // 通过管道读端接收消息
		if (ret == -1) {  // 接收失败
			free(cmsg);  // 释放控制消息内存
			return -2;  // 返回错误
		}
		fd = *(int*)CMSG_DATA(cmsg);  // 从控制消息数据区提取文件描述符
		free(cmsg);  // 释放控制消息内存
		return 0;  // 返回成功
	}

	// 功能：通过进程间管道发送套接字描述符及对应的地址信息
	int SendSocket(int fd, const sockaddr_in* addrin) {//发送套接字
		struct msghdr msg;  // 消息头结构
		iovec iov;  // I/O向量，用于存储地址信息
		char buf[20] = "";  // 地址信息缓冲区
		bzero(&msg, sizeof(msg));  // 初始化消息头为0
		memcpy(buf, addrin, sizeof(sockaddr_in));  // 将地址信息复制到缓冲区
		iov.iov_base = buf;  // 设置I/O向量的基地址
		iov.iov_len = sizeof(buf);  // 设置I/O向量的长度
		msg.msg_iov = &iov;  // 关联I/O向量到消息头
		msg.msg_iovlen = 1;  // 设置I/O向量数量

		// 分配控制消息内存，用于存储套接字描述符
		cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));  // 分配控制消息结构内存
		if (cmsg == NULL)return -1;  // 内存分配失败，返回错误
		cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 设置控制消息长度
		cmsg->cmsg_level = SOL_SOCKET;  // 控制消息级别为套接字层
		cmsg->cmsg_type = SCM_RIGHTS;  // 控制消息类型为传递文件描述符
		*(int*)CMSG_DATA(cmsg) = fd;  // 将套接字描述符存入控制消息数据区
		msg.msg_control = cmsg;  // 关联控制消息到消息头
		msg.msg_controllen = cmsg->cmsg_len;  // 设置控制消息长度

		ssize_t ret = sendmsg(pipes[1], &msg, 0);  // 通过管道写端发送消息
		free(cmsg);  // 释放控制消息内存
		if (ret == -1) {  // 发送失败
			printf("********errno %d msg:%s\n", errno, strerror(errno));  // 打印错误信息
			return -2;  // 返回错误
		}
		return 0;  // 返回成功
	}

	// 功能：通过进程间管道接收套接字描述符及对应的地址信息
	int RecvSocket(int& fd, sockaddr_in* addrin)
	{
		msghdr msg;  // 消息头结构
		iovec iov;  // I/O向量，用于接收地址信息
		char buf[20] = "";  // 地址信息接收缓冲区
		bzero(&msg, sizeof(msg));  // 初始化消息头为0
		iov.iov_base = buf;  // 设置I/O向量的基地址
		iov.iov_len = sizeof(buf);  // 设置I/O向量的长度
		msg.msg_iov = &iov;  // 关联I/O向量到消息头
		msg.msg_iovlen = 1;  // 设置I/O向量数量

		cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));  // 分配控制消息结构内存
		if (cmsg == NULL)return -1;  // 内存分配失败，返回错误
		cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 设置控制消息长度
		cmsg->cmsg_level = SOL_SOCKET;  // 控制消息级别为套接字层
		cmsg->cmsg_type = SCM_RIGHTS;  // 控制消息类型为传递文件描述符
		msg.msg_control = cmsg;  // 关联控制消息到消息头
		msg.msg_controllen = CMSG_LEN(sizeof(int));  // 设置控制消息长度
		ssize_t ret = recvmsg(pipes[0], &msg, 0);  // 通过管道读端接收消息
		if (ret == -1) {  // 接收失败
			free(cmsg);  // 释放控制消息内存
			return -2;  // 返回错误
		}
		memcpy(addrin, buf, sizeof(sockaddr_in));  // 从缓冲区复制地址信息到目标结构
		fd = *(int*)CMSG_DATA(cmsg);  // 从控制消息数据区提取套接字描述符
		free(cmsg);  // 释放控制消息内存
		return 0;  // 返回成功
	}

	// 功能：将当前进程切换为守护进程（脱离终端、后台运行）
	static int SwitchDeamon() {
		pid_t ret = fork();  // 第一次fork，创建子进程
		if (ret == -1)return -1;  // fork失败，返回错误
		if (ret > 0)exit(0);  // 父进程退出，子进程成为孤儿进程被init收养
		// 子进程成为新会话组长，脱离原终端
		ret = setsid();  // 创建新的会话，子进程成为会话组长
		if (ret == -1)return -2;  // setsid失败，返回错误
		ret = fork();  // 第二次fork，防止进程再次打开终端
		if (ret == -1)return -3;  // fork失败，返回错误
		if (ret > 0)exit(0);  // 第一个子进程退出，第二个子进程不再是会话组长
		// 关闭标准输入、输出、错误流
		for (int i = 0; i < 3; i++) close(i);  // 关闭文件描述符0、1、2
		umask(0);  // 重置文件创建掩码
		signal(SIGCHLD, SIG_IGN);  // 忽略子进程退出信号，避免僵尸进程
		return 0;  // 返回成功
	}

private:
	CFunctionBase* m_func;  // 子进程入口函数的基类指针
	pid_t m_pid;  // 子进程ID
	int pipes[2];  // 进程间通信的管道描述符数组
};