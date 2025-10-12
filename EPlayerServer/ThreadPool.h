#pragma once  // 防止头文件重复包含
#include "Epoll.h"  // 包含Epoll相关头文件
#include "Thread.h"  // 包含线程相关头文件
#include "Function.h"  // 包含函数对象相关头文件
#include "Socket.h"  // 包含套接字相关头文件

class CThreadPool  // 线程池类定义
{
public:
	CThreadPool() {  // 构造函数
		m_server = NULL;  // 初始化服务器套接字指针为NULL
		timespec tp = { 0,0 };  // 定义时间结构体并初始化为0
		clock_gettime(CLOCK_REALTIME, &tp);  // 获取当前实时时间
		char* buf = NULL;  // 字符缓冲区指针初始化为NULL
		asprintf(&buf, "%d.%d.sock", tp.tv_sec % 100000, tp.tv_nsec % 1000000);  // 生成唯一的套接字路径名
		if (buf != NULL) {  // 若内存分配成功
			m_path = buf;  // 将路径名存入m_path
			free(buf);  // 释放临时缓冲区
		}//有问题的话，在start接口里面判断m_path来解决问题。
		usleep(1);  // 休眠1微秒，避免时间戳重复
	}
	~CThreadPool() {  // 析构函数
		Close();  // 调用Close方法释放资源
	}
	CThreadPool(const CThreadPool&) = delete;  // 禁用拷贝构造函数
	CThreadPool& operator=(const CThreadPool&) = delete;  // 禁用赋值运算符
public:
	int Start(unsigned count) {  // 启动线程池，参数为线程数量
		int ret = 0;  // 定义返回值变量
		if (m_server != NULL)return -1;//已经初始化了，直接返回错误
		if (m_path.size() == 0)return -2;//构造函数失败！！！返回错误
		m_server = new CSocket();  // 创建服务器套接字对象
		if (m_server == NULL)return -3;  // 若创建失败，返回错误
		ret = m_server->Init(CSockParam(m_path, SOCK_ISSERVER));  // 初始化服务器套接字
		if (ret != 0)return -4;  // 若初始化失败，返回错误
		ret = m_epoll.Create(count);  // 创建Epoll实例
		if (ret != 0)return -5;  // 若创建失败，返回错误
		ret = m_epoll.Add(*m_server, EpollData((void*)m_server));  // 将服务器套接字加入Epoll监控
		if (ret != 0)return -6;  // 若添加失败，返回错误
		m_threads.resize(count);  // 调整线程容器大小为指定数量
		for (unsigned i = 0; i < count; i++) {  // 循环创建线程
			m_threads[i] = new CThread(&CThreadPool::TaskDispatch, this);  // 创建线程，绑定任务分发函数
			if (m_threads[i] == NULL)return -7;  // 若线程创建失败，返回错误
			ret = m_threads[i]->Start();  // 启动线程
			if (ret != 0)return -8;  // 若启动失败，返回错误
		}
		return 0;  // 成功返回0
	}
	void Close() {  // 关闭线程池，释放资源
		m_epoll.Close();  // 关闭Epoll实例
		if (m_server) {  // 若服务器套接字存在
			CSocketBase* p = m_server;  // 临时保存指针
			m_server = NULL;  // 重置指针
			delete p;  // 释放服务器套接字
		}
		for (auto thread : m_threads)  // 遍历线程容器
		{
			if (thread)delete thread;  // 释放线程对象
		}
		m_threads.clear();  // 清空线程容器
		unlink(m_path);  // 删除本地套接字文件
	}
	template<typename _FUNCTION_, typename... _ARGS_>  // 模板函数，添加任务到线程池
	int AddTask(_FUNCTION_ func, _ARGS_... args) {
		static thread_local CSocket client;  // 线程局部存储的客户端套接字
		int ret = 0;  // 定义返回值变量
		if (client == -1) {  // 若客户端套接字未初始化
			ret = client.Init(CSockParam(m_path, 0));  // 初始化客户端套接字
			if (ret != 0)return -1;  // 若初始化失败，返回错误
			ret = client.Link();  // 连接到线程池服务器
			if (ret != 0)return -2;  // 若连接失败，返回错误
		}
		CFunctionBase* base = new CFunction< _FUNCTION_, _ARGS_...>(func, args...);  // 创建函数对象
		if (base == NULL)return -3;  // 若创建失败，返回错误
		Buffer data(sizeof(base));  // 创建缓冲区，大小为函数对象指针大小
		memcpy(data, &base, sizeof(base));  // 将函数对象指针复制到缓冲区
		ret = client.Send(data);  // 发送缓冲区数据到线程池
		if (ret != 0) {  // 若发送失败
			delete base;  // 释放函数对象
			return -4;  // 返回错误
		}
		return 0;  // 成功返回0
	}

	size_t Size()const { return m_threads.size(); }  // 返回线程池中的线程数量
private:
	int TaskDispatch() {  // 任务分发函数，由线程执行
		while (m_epoll != -1) {  // 当Epoll实例有效时循环
			EPEvents events;  // 存储Epoll事件的容器
			int ret = 0;  // 定义返回值变量
			ssize_t esize = m_epoll.WaitEvents(events);  // 等待Epoll事件
			if (esize > 0) {  // 若有事件发生
				for (ssize_t i = 0; i < esize; i++) {  // 遍历所有事件
					if (events[i].events & EPOLLIN) {  // 若为读事件
						CSocketBase* pClient = NULL;  // 客户端套接字指针
						if (events[i].data.ptr == m_server) {//客户端请求连接
							ret = m_server->Link(&pClient);  // 接受客户端连接
							if (ret != 0)continue;  // 若失败，继续下一个事件
							ret = m_epoll.Add(*pClient, EpollData((void*)pClient));  // 将客户端套接字加入Epoll监控
							if (ret != 0) {  // 若添加失败
								delete pClient;  // 释放客户端套接字
								continue;  // 继续下一个事件
							}
						}
						else {//客户端的数据来了
							pClient = (CSocketBase*)events[i].data.ptr;  // 获取客户端套接字
							if (pClient) {  // 若客户端套接字有效
								CFunctionBase* base = NULL;  // 函数对象指针
								Buffer data(sizeof(base));  // 缓冲区，用于接收函数对象指针
								ret = pClient->Recv(data);  // 从客户端接收数据
								if (ret <= 0) {  // 若接收失败或连接关闭
									m_epoll.Del(*pClient);  // 将客户端套接字从Epoll中移除
									delete pClient;  // 释放客户端套接字
									continue;  // 继续下一个事件
								}
								memcpy(&base, (char*)data, sizeof(base));  // 从缓冲区复制函数对象指针
								if (base != NULL) {  // 若函数对象指针有效
									(*base)();  // 执行函数对象
									delete base;  // 释放函数对象
								}
							}
						}
					}
				}
			}
		}
		return 0;  // 函数结束返回0
	}
private:
	CEpoll m_epoll;  // Epoll实例，用于I/O多路复用
	std::vector<CThread*> m_threads;  // 存储线程对象指针的容器
	CSocketBase* m_server;  // 服务器套接字，用于接收任务
	Buffer m_path;  // 本地套接字文件路径
};