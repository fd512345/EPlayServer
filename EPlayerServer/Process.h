#pragma once
#include "Function.h"  // 包含自定义的 Function.h 头文件，定义了 CFunction 类
#include <sys/socket.h>  // 包含系统数据类型定义，如 pid_t 等
#include <memory.h>  // 包含内存操作函数，如 memset 等
#include <sys/stat.h>  // 包含系统文件状态相关操作的头文件，用于文件权限、属性等操作
#include <fcntl.h>     // 包含文件控制相关操作的头文件，用于打开、创建文件等操作
#include <signal.h>    // 包含信号处理相关操作的头文件，用于处理进程间信号


class CProcess
{
public:
	CProcess() {
		m_func = NULL;  // 构造函数中初始化成员变量 m_func 为 NULL
		memset(pipes, 0, sizeof(pipes));  // 初始化管道数组 pipes 为 0
	}
	~CProcess() {
		if (m_func != NULL) {
			delete m_func;  // 释放 m_func 指向的 CFunction 对象的内存
			m_func = NULL;  // 将指针置空，防止野指针
		}
	}

	// 模板函数，用于设置入口函数，支持任意函数类型和可变参数
	template<typename _FUNCTION_, typename... _ARGS_>
	int SetEntryFunction(_FUNCTION_ func, _ARGS_... args)
	{
		// 为函数对象分配内存，将传入的函数和参数封装到 CFunction 对象中
		m_func = new CFunction<_FUNCTION_, _ARGS_...>(func, args...);
		return 0;  // 成功返回 0
	}

	//子进程关闭写端、主进程关闭读端是为了合理利用套接字对进行进程间单向通信，保证程序的正确性、资源的合理使用以及逻辑的清晰性。
	int CreateSubProcess() {
		if (m_func == NULL) return -1;  // 检查函数指针是否为空，为空则返回 -1
		int ret = socketpair(AF_LOCAL, SOCK_STREAM, 0, pipes);  // 创建本地域的流式套接字对，用于进程间通信
		if (ret == -1) return -2;  // 若套接字对创建失败，返回 -2
		pid_t pid = fork();  // 创建子进程
		if (pid == -1) return -3;  // 若 fork 失败，返回 -3
		if (pid == 0) {  // 子进程分支
			close(pipes[1]);  // 子进程关闭套接字对的写端
			pipes[1] = 0;  // 将写端描述符置 0
			ret = (*m_func)();  // 调用入口函数
			_exit(0);  // 子进程退出，使用 _exit 避免调用全局析构函数
		}
		// 主进程分支
		close(pipes[0]);  // 主进程关闭套接字对的读端
		pipes[0] = 0;  // 将读端描述符置 0
		m_pid = pid;  // 记录子进程 ID
		return 0;  // 主进程成功返回 0
	}

	//`SendFD`函数是CProcess类中主进程调用的方法，通过套接字对pipes[1]，借助控制消息向子进程发送文件描述符，同时附带"edoyun"和"jueding"两段数据。
	int SendFD(int fd) {//主进程完成
		struct msghdr msg;  // 定义消息头结构体，用于 sendmsg 函数发送消息
		//代码中定义了两段普通数据（"edoyun" 和 "jueding"），通过 iovec 结构体数组关联到消息头。这部分是可选的附加数据，
		//并非传递文件描述符的核心，但 sendmsg 要求至少有一个有效的数据段（否则可能发送失败）
		iovec iov[2];  // 定义 I/O 向量数组，用于存储要发送的多段数据

		iov[0].iov_base = (char*)"edoyun";  // 第一段数据的起始地址，内容为 "edoyun"
		iov[0].iov_len = 7;  // 第一段数据的长度，7 个字节
		iov[1].iov_base = (char*)"jueding";  // 第二段数据的起始地址，内容为 "jueding"
		iov[1].iov_len = 8;  // 第二段数据的长度，8 个字节
		msg.msg_iov = iov;  // 将 I/O 向量数组设置到消息头中
		msg.msg_iovlen = 2;  // 指定 I/O 向量数组的元素个数，即 2 段数据

		// 下面的数据，才是我们需要传递的。
		cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));  // 分配并初始化控制消息头内存
		if (cmsg == NULL) return -1;  // 内存分配失败返回 -1
		cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 设置控制消息长度
		cmsg->cmsg_level = SOL_SOCKET;  // 设置控制消息协议层级为套接字层
		cmsg->cmsg_type = SCM_RIGHTS;  // 设置控制消息类型为传递文件描述符
		*(int*)CMSG_DATA(cmsg) = fd;  // 将文件描述符 fd 存入控制消息数据部分
		msg.msg_control = cmsg;  // 将控制消息头关联到消息头
		msg.msg_controllen = cmsg->cmsg_len;  // 设置控制消息长度

		ssize_t ret = sendmsg(pipes[1], &msg, 0);  // 通过 pipes[1] 发送带控制消息的消息
		if (ret == -1) {  // 发送失败
			free(cmsg);  // 释放控制消息头内存
			return -2;  // 发送失败返回 -2
		}
		free(cmsg);  // 发送成功后释放控制消息头内存
		return 0;  // 成功返回 0	
	}

	int RecvFD(int& fd)
	{
		struct msghdr msg;  // 定义消息头结构体，用于 sendmsg/recvmsg 等函数
		iovec iov[2];  // 定义 I/O 向量数组，用于存储多段要发送/接收的数据
		char buf[2][10] = { "edoyun","jueding" };  // 定义二维字符数组，存储两段字符串数据
		iov[0].iov_base = buf[0];  // 设置第一段数据的起始地址为 buf[0]
		iov[0].iov_len = sizeof(buf[0]);  // 设置第一段数据的长度为 7 字节
		iov[1].iov_base = buf[1];  // 设置第二段数据的起始地址为 buf[1]
		iov[1].iov_len = sizeof(buf[1]);  // 设置第二段数据的长度为 8 字节
		msg.msg_iov = iov;  // 将 I/O 向量数组关联到消息头
		msg.msg_iovlen = 2;  // 指定 I/O 向量数组的元素个数，即 2 段数据

		// 分配并初始化控制消息头内存，用于接收文件描述符
		cmsghdr* cmsg = (cmsghdr*)calloc(1, CMSG_LEN(sizeof(int)));
		if (cmsg == NULL) return -1;  // 内存分配失败返回 -1
		cmsg->cmsg_len = CMSG_LEN(sizeof(int));  // 设置控制消息长度
		cmsg->cmsg_level = SOL_SOCKET;  // 设置控制消息协议层级为套接字层
		cmsg->cmsg_type = SCM_RIGHTS;  // 设置控制消息类型为接收文件描述符
		msg.msg_control = cmsg;  // 将控制消息头关联到消息头
		msg.msg_controllen = CMSG_LEN(sizeof(int));  // 设置控制消息长度
		ssize_t ret = recvmsg(pipes[0], &msg, 0);// 通过 pipes[0] 套接字接收消息，消息头为 &msg，标志为 0
		if (ret == -1) {  // 接收失败
			free(cmsg);  // 释放控制消息头内存
			return -2;  // 接收失败返回 -2
		}
		fd = *(int*)CMSG_DATA(cmsg);  // 从控制消息数据部分提取接收到的文件描述符，存入引用参数 fd 
		free(cmsg);  // 释放控制消息头内存
		return 0;  // 成功返回 0
	}

	static int SwitchDeamon() {
		pid_t ret = fork();  // 创建子进程，返回值存入 ret
		if (ret == -1) return -1;  // fork 失败返回 -1
		if (ret > 0) exit(0);  // 主进程（父进程）退出，//主进程到此为止
		//子进程内容如下
		ret = setsid();  // 子进程创建新会话，成为会话组长
		if (ret == -1) return -2;  // setsid 失败返回 -2，//失败，则返回
		ret = fork();  // 子进程再次创建子进程（孙进程）
		if (ret == -1) return -3;  // 再次 fork 失败返回 -3
		if (ret > 0) exit(0);  // 子进程退出，//子进程到此为止
		//孙进程的内容如下，进入守护状态
		for (int i = 0; i < 3; i++) close(i);  // 关闭标准输入、标准输出、标准错误输出对应的文件描述符（0、1、2）
		umask(0);  // 设置文件创建掩码为 0，不屏蔽任何权限
		signal(SIGCHLD, SIG_IGN);  // 忽略子进程退出信号 SIGCHLD
		return 0;  // 函数执行成功，返回 0

	}

private:
	CFunctionBase* m_func;  // 指向 CFunction 类对象的指针，用于存储函数相关信息
	pid_t m_pid;  // 存储子进程的进程 ID
	int pipes[2];  // 用于进程间通信的管道数组
};
