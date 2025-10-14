#pragma once  // 防止头文件被重复包含
#include "Thread.h"  // 包含线程相关类定义
#include "Epoll.h"  // 包含Epoll相关类定义
#include "Socket.h"  // 包含Socket相关类定义
#include <list>  // 包含链表容器头文件
#include <sys/timeb.h>  // 包含ftime函数相关定义，用于获取时间
#include <stdarg.h>  // 包含可变参数相关宏定义
#include <sstream>  // 包含字符串流相关定义
#include <sys/stat.h>  // 包含文件状态相关函数定义

// 日志级别枚举，定义不同严重程度的日志类型
enum LogLevel {
	LOG_INFO,  // 信息级日志
	LOG_DEBUG,  // 调试级日志
	LOG_WARNING,  // 警告级日志
	LOG_ERROR,  // 错误级日志
	LOG_FATAL  // 致命级日志
};

// 日志信息类，用于封装一条日志的具体内容和相关属性
class LogInfo {
public:
	// 带格式化字符串的构造函数，用于创建包含格式化信息的日志对象
	LogInfo(
		const char* file, int line, const char* func,
		pid_t pid, pthread_t tid, int level,
		const char* fmt, ...);
	// 无格式化字符串的构造函数，用于创建需手动添加内容的日志对象
	LogInfo(
		const char* file, int line, const char* func,
		pid_t pid, pthread_t tid, int level);
	// 带二进制数据的构造函数，用于创建包含二进制数据的日志对象
	LogInfo(const char* file, int line, const char* func,
		pid_t pid, pthread_t tid, int level,
		void* pData, size_t nSize);

	// 析构函数，若标记为自动处理则输出日志
	~LogInfo();
	// 重载Buffer类型转换运算符，用于获取日志内容缓冲区
	operator Buffer()const {
		return m_buf;
	}
	// 重载<<运算符，用于向日志内容追加数据
	template<typename T>
	LogInfo& operator<<(const T& data) {
		std::stringstream stream;  // 创建字符串流对象
		stream << data;  // 将数据写入字符串流
		m_buf += stream.str().c_str();  // 将字符串流内容追加到日志缓冲区
		return *this;  // 返回当前对象引用，支持链式调用
	}
private:
	bool bAuto;  // 标记是否自动输出日志（析构时），默认为false
	Buffer m_buf;  // 存储日志内容的缓冲区
};

// 日志服务器类，负责日志的收集、处理和写入文件
class CLoggerServer
{
public:
	// 构造函数，初始化线程对象，设置日志文件路径
	CLoggerServer() :
		m_thread(&CLoggerServer::ThreadFunc, this)  // 初始化线程，绑定线程函数
	{
		m_server = NULL;  // 初始化服务器套接字指针为NULL
		char curpath[256] = "";  // 存储当前工作目录
		getcwd(curpath, sizeof(curpath));  // 获取当前工作目录
		m_path = curpath;  // 拼接日志文件路径（当前目录/log/时间.log）
		m_path += "/log/" + GetTimeStr() + ".log";
		printf("%s(%d):[%s]path=%s\n", __FILE__, __LINE__, __FUNCTION__, (char*)m_path);  // 打印日志路径
	}
	// 析构函数，关闭日志服务器相关资源
	~CLoggerServer() {
		Close();  // 调用Close方法释放资源
	}
public:
	CLoggerServer(const CLoggerServer&) = delete;  // 禁用拷贝构造函数
	CLoggerServer& operator=(const CLoggerServer&) = delete;  // 禁用赋值运算符
public:
	// 启动日志服务器，初始化相关资源并启动线程
	int Start() {
		if (m_server != NULL)return -1;  // 若服务器已启动，返回错误
		if (access("log", W_OK | R_OK) != 0) {  // 检查log目录是否存在，不存在则创建
			mkdir("log", S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH);  // 创建log目录，设置权限
		}
		m_file = fopen(m_path, "w+");  // 打开日志文件，以读写方式创建
		if (m_file == NULL)return -2;  // 文件打开失败，返回错误
		int ret = m_epoll.Create(1);  // 创建Epoll实例
		if (ret != 0)return -3;  // Epoll创建失败，返回错误
		m_server = new CSocket();  // 创建服务器套接字对象
		if (m_server == NULL) {  // 套接字创建失败，释放资源并返回错误
			Close();
			return -4;
		}
		// 初始化服务器套接字（本地套接字，服务器模式，地址复用）
		ret = m_server->Init(CSockParam("./log/server.sock", (int)SOCK_ISSERVER | SOCK_ISREUSE));
		if (ret != 0) {  // 初始化失败，释放资源并返回错误
			Close();
			return -5;
		}
		// 将服务器套接字添加到Epoll，监听读事件和错误事件
		ret = m_epoll.Add(*m_server, EpollData((void*)m_server), EPOLLIN | EPOLLERR);
		if (ret != 0) {  // 添加失败，释放资源并返回错误
			Close();
			return -6;
		}
		ret = m_thread.Start();  // 启动线程
		if (ret != 0) {  // 线程启动失败，打印错误信息并释放资源
			printf("%s(%d):<%s> pid=%d errno:%d msg:%s ret:%d\n",
				__FILE__, __LINE__, __FUNCTION__, getpid(), errno, strerror(errno), ret);
			Close();
			return -7;
		}
		return 0;  // 启动成功，返回0
	}
	// 关闭日志服务器，释放相关资源
	int Close() {
		if (m_server != NULL) {  // 若服务器套接字存在，删除并置空
			CSocketBase* p = m_server;
			m_server = NULL;
			delete p;
		}
		m_epoll.Close();  // 关闭Epoll实例
		m_thread.Stop();  // 停止线程
		return 0;  // 关闭成功，返回0
	}
	// 静态方法，用于向日志服务器发送日志信息
	static void Trace(const LogInfo& info) {
		int ret = 0;  // 存储函数调用返回值
		static thread_local CSocket client;  // 线程局部的客户端套接字，每个线程一个
		if (client == -1) {  // 若客户端套接字未初始化
			// 初始化客户端套接字（连接到本地日志服务器套接字）
			ret = client.Init(CSockParam("./log/server.sock", 0));
			if (ret != 0) {  // 初始化失败，调试模式下打印信息
#ifdef _DEBUG
				printf("%s(%d):[%s]ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);
#endif
				return;
			}
			printf("%s(%d):[%s]ret=%d client=%d\n", __FILE__, __LINE__, __FUNCTION__, ret, (int)client);
			ret = client.Link();  // 连接到日志服务器
			printf("%s(%d):[%s]ret=%d client=%d\n", __FILE__, __LINE__, __FUNCTION__, ret, (int)client);
			if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 连接失败，打印错误
		}
		ret = client.Send(info);  // 发送日志信息到服务器
		printf("%s(%d):[%s]ret=%d client=%d\n", __FILE__, __LINE__, __FUNCTION__, ret, (int)client);
	}
	// 静态方法，获取当前时间字符串（格式：年-月-日_时-分-秒.毫秒）
	static Buffer GetTimeStr() {
		Buffer result(128);  // 创建缓冲区存储时间字符串
		timeb tmb;  // 用于获取时间（包含毫秒）
		ftime(&tmb);  // 获取当前时间
		tm* pTm = localtime(&tmb.time);  // 转换为本地时间
		// 格式化时间字符串并存储到缓冲区
		int nSize = snprintf(result, result.size(),
			"%04d-%02d-%02d_%02d-%02d-%02d.%03d",
			pTm->tm_year + 1900, pTm->tm_mon + 1, pTm->tm_mday,
			pTm->tm_hour, pTm->tm_min, pTm->tm_sec,
			tmb.millitm
		);
		result.resize(nSize);  // 调整缓冲区大小为实际字符串长度
		return result;  // 返回时间字符串
	}
private:
	// 线程函数，负责处理客户端连接和日志数据接收
	int ThreadFunc() {
		printf("%s(%d):[%s] %d\n", __FILE__, __LINE__, __FUNCTION__, m_thread.isValid());
		printf("%s(%d):[%s] %d\n", __FILE__, __LINE__, __FUNCTION__, (int)m_epoll);
		printf("%s(%d):[%s] %p\n", __FILE__, __LINE__, __FUNCTION__, m_server);
		EPEvents events;  // 存储Epoll事件
		std::map<int, CSocketBase*> mapClients;  // 存储客户端套接字映射（文件描述符到套接字对象）
		// 循环处理事件，直到线程结束、Epoll关闭或服务器套接字为空
		while (m_thread.isValid() && (m_epoll != -1) && (m_server != NULL)) {
			ssize_t ret = m_epoll.WaitEvents(events, 1);  // 等待Epoll事件，超时时间1毫秒
			if (ret < 0)break;  // 等待失败，退出循环
			if (ret > 0) {  // 有事件发生
				ssize_t i = 0;
				for (; i < ret; i++) {  // 遍历所有事件
					if (events[i].events & EPOLLERR) {  // 错误事件，退出循环
						break;
					}
					else if (events[i].events & EPOLLIN) {  // 读事件
						if (events[i].data.ptr == m_server) {  // 服务器套接字的读事件（新连接）
							CSocketBase* pClient = NULL;
							int r = m_server->Link(&pClient);  // 接受客户端连接
							printf("%s(%d):[%s]ret=%d \n", __FILE__, __LINE__, __FUNCTION__, r);
							if (r < 0) continue;  // 接受失败，继续处理下一个事件
							// 将新客户端套接字添加到Epoll，监听读事件和错误事件
							r = m_epoll.Add(*pClient, EpollData((void*)pClient), EPOLLIN | EPOLLERR);
							printf("%s(%d):[%s]ret=%d \n", __FILE__, __LINE__, __FUNCTION__, r);
							if (r < 0) {  // 添加失败，删除客户端套接字
								delete pClient;
								continue;
							}
							// 更新客户端映射，若已存在则先释放旧对象
							auto it = mapClients.find(*pClient);
							if (it != mapClients.end()) {
								if (it->second)delete it->second;
							}
							mapClients[*pClient] = pClient;  // 存储新客户端
							printf("%s(%d):[%s]ret=%d \n", __FILE__, __LINE__, __FUNCTION__, r);
						}
						else {  // 客户端套接字的读事件（接收数据）
							printf("%s(%d):[%s]ptr=%p \n", __FILE__, __LINE__, __FUNCTION__, events[i].data.ptr);
							CSocketBase* pClient = (CSocketBase*)events[i].data.ptr;  // 获取客户端套接字
							if (pClient != NULL) {  // 客户端套接字有效
								Buffer data(1024 * 1024);  // 创建缓冲区存储接收的数据
								int r = pClient->Recv(data);  // 接收数据
								if (r <= 0) {  // 接收失败或连接关闭，移除客户端
									mapClients[*pClient] = NULL;
									delete pClient;
								}
								else {  // 接收成功，写入日志
									printf("%s(%d):[%s]data=%s \n", __FILE__, __LINE__, __FUNCTION__, (char*)data);
									WriteLog(data);
								}
								printf("%s(%d):[%s]ret=%d \n", __FILE__, __LINE__, __FUNCTION__, r);
							}
						}
					}
				}
				if (i != ret) {  // 处理事件过程中出错，退出循环
					break;
				}
			}
		}
		// 释放所有客户端套接字资源
		for (auto it = mapClients.begin(); it != mapClients.end(); it++) {
			if (it->second) {
				delete it->second;
			}
		}
		mapClients.clear();  // 清空客户端映射
		return 0;  // 线程函数结束
	}
	// 将日志数据写入文件
	void WriteLog(const Buffer& data) {
		if (m_file != NULL) {  // 若文件指针有效
			FILE* pFile = m_file;  // 获取文件指针
			fwrite((char*)data, 1, data.size(), pFile);  // 写入日志数据
			fflush(pFile);  // 刷新缓冲区，确保数据写入文件
#ifdef _DEBUG
			printf("%s", (char*)data);  // 调试模式下，同时打印到控制台
#endif
		}
	}
private:
	CThread m_thread;  // 线程对象，用于处理日志接收
	CEpoll m_epoll;  // Epoll对象，用于I/O多路复用
	CSocketBase* m_server;  // 服务器套接字，用于接收客户端连接
	Buffer m_path;  // 日志文件路径
	FILE* m_file;  // 日志文件指针
};

// 日志宏定义，用于便捷地输出不同级别的日志
#ifndef TRACE
// 带格式化参数的日志宏（直接发送日志）
#define TRACEI(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_INFO, __VA_ARGS__))
#define TRACED(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_DEBUG, __VA_ARGS__))
#define TRACEW(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_WARNING, __VA_ARGS__))
#define TRACEE(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_ERROR, __VA_ARGS__))
#define TRACEF(...) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_FATAL, __VA_ARGS__))

// 支持链式操作的日志宏（通过<<追加内容，析构时发送）
#define LOGI LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_INFO)
#define LOGD LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_DEBUG)
#define LOGW LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_WARNING)
#define LOGE LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_ERROR)
#define LOGF LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_FATAL)

// 二进制数据日志宏（以十六进制和ASCII形式输出）
#define DUMPI(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_INFO, data, size))
#define DUMPD(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_DEBUG, data, size))
#define DUMPW(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_WARNING, data, size))  // 原代码此处有语法错误，已修正
#define DUMPE(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_ERROR, data, size))  // 原代码此处有语法错误，已修正
#define DUMPF(data, size) CLoggerServer::Trace(LogInfo(__FILE__, __LINE__, __FUNCTION__, getpid(), pthread_self(), LOG_FATAL, data, size))  // 原代码此处有语法错误，已修正
#endif