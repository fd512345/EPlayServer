#pragma once
#include "Thread.h"    // 包含线程相关的头文件，用于线程操作
#include "Epoll.h"     // 包含epoll相关的头文件，用于I/O多路复用
#include "Socket.h"    // 包含套接字相关的头文件，用于网络通信

class CLoggerServer
{
public:
	CLoggerServer() :
		m_thread(CLoggerServer::ThreadFunc, this)  // 初始化列表，将m_thread对象绑定到CLoggerServer类的ThreadFunc成员函数，并传入当前对象指针this
	{
		m_server = NULL;  // 初始化m_server指针为NULL
	}
	~CLoggerServer() {  // CLoggerServer类的析构函数
		Close();       // 析构时调用Close方法，释放资源
	}
public:
	CLoggerServer(const CLoggerServer&) = delete;  // 删除拷贝构造函数，禁止对象拷贝
	CLoggerServer& operator=(const CLoggerServer&) = delete;  // 删除赋值运算符，禁止对象赋值
public:
	//日志服务器的启动
	int Start() {
		if (m_server != NULL) return -1;  // 若m_server非空（已初始化），返回-1
		int ret = m_epoll.Create(1);  // 调用m_epoll的Create方法，创建epoll实例
		if (ret != 0) return -2;  // 若创建失败，返回-2
		m_server = new CLocalSocket();  // 新建CLocalSocket对象，赋值给m_server
		if (m_server == NULL) {  // 若新建失败（m_server为NULL）
			Close();  // 关闭epoll
			return -3;  // 返回-3
		}
		// 调用m_server的Init方法，初始化套接字，参数为本地套接字路径和服务端标识
		ret = m_server->Init(CSockParam("./log/server.sock", (int)SOCK_ISSERVER));
		if (ret != 0) {  // 若初始化失败
			Close();  // 调用Close方法释放资源
			return -4;  // 返回-4
		}
		ret = m_thread.Start();  // 调用m_thread的Start方法启动线程，并将返回值赋给ret
		if (ret != 0) {  // 如果启动线程失败（返回值非0）
			Close();  // 调用Close方法释放资源
			return -5;  // 返回-5表示启动线程失败
		}
		return 0;  // 启动成功，返回0
	}
	int ThreadFunc() {
		return 0;  // 线程函数，直接返回0
	}
	int Close() {
		if (m_server != NULL) {  // 如果m_server不为空（存在服务器套接字对象）
			CSocketBase* p = m_server;  // 临时指针p指向m_server
			m_server = NULL;  // 将m_server置为NULL
			delete p;  // 删除p指向的对象，释放内存
		}
		m_epoll.Close();  // 调用m_epoll的Close方法，关闭epoll相关资源
		m_thread.Stop();  // 调用m_thread的Stop方法，停止线程
		return 0;  // 返回0表示关闭操作成功
	}
private:
	CThread m_thread;  // 线程对象，用于服务器的线程操作
	CEpoll m_epoll;    // epoll对象，用于I/O多路复用
	CSocketBase* m_server;  // 套接字基类指针，指向服务器套接字对象
};

