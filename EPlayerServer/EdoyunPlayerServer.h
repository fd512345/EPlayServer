#pragma once  // 防止头文件被多次包含
#include "Logger.h"  // 包含日志相关类定义
#include "CServer.h"  // 包含CServer和CBusiness等类定义
#include <map>  // 包含std::map容器头文件

/*
* 1. 客户端的地址问题
* 2. 连接回调的参数问题
* 3. 接收回调的参数问题
*/

// 宏定义：若ret非0则输出错误日志并返回err
#define ERR_RETURN(ret, err) if(ret!=0){TRACEE("ret= %d errno = %d msg = [%s]", ret, errno, strerror(errno));return err;}

// 宏定义：若ret非0则输出警告日志并继续循环
#define WARN_CONTINUE(ret) if(ret!=0){TRACEW("ret= %d errno = %d msg = [%s]", ret, errno, strerror(errno));continue;}

// 继承自CBusiness，实现自定义业务逻辑
class CEdoyunPlayerServer :
	public CBusiness
{
public:
	// 构造函数，初始化父类CBusiness，设置线程池和epoll的数量
	CEdoyunPlayerServer(unsigned count) :CBusiness() {
		m_count = count;
	}

	// 析构函数，释放资源
	~CEdoyunPlayerServer() {
		m_epoll.Close();  // 关闭epoll实例
		m_pool.Close();  // 关闭线程池
		// 遍历客户端映射表，释放所有客户端socket资源
		for (auto it : m_mapClients) {
			if (it.second) {
				delete it.second;
			}
		}
		m_mapClients.clear();  // 清空客户端映射表
	}

	// 重写CBusiness的纯虚函数，实现业务处理逻辑
	virtual int BusinessProcess(CProcess* proc) {
		using namespace std::placeholders;  // 引入占位符命名空间
		int ret = 0;

		// 设置连接回调函数，绑定到当前对象的Connected方法，参数为客户端socket
		ret = setConnectedCallback(&CEdoyunPlayerServer::Connected, this, _1);
		ERR_RETURN(ret, -1);  // 若失败则输出错误并返回-1

		// 设置接收数据回调函数，绑定到当前对象的Received方法，参数为客户端socket和数据
		ret = setRecvCallback(&CEdoyunPlayerServer::Received, this, _1, _2);
		ERR_RETURN(ret, -2);  // 若失败则输出错误并返回-2

		// 创建epoll实例，大小为m_count
		ret = m_epoll.Create(m_count);
		ERR_RETURN(ret, -1);  // 若失败则输出错误并返回-1

		// 启动线程池，线程数量为m_count
		ret = m_pool.Start(m_count);
		ERR_RETURN(ret, -2);  // 若失败则输出错误并返回-2

		// 向线程池添加m_count个任务，任务为当前对象的ThreadFunc方法
		for (unsigned i = 0; i < m_count; i++) {
			ret = m_pool.AddTask(&CEdoyunPlayerServer::ThreadFunc, this);
			ERR_RETURN(ret, -3);  // 若失败则输出错误并返回-3
		}

		int sock = 0;  // 客户端socket描述符
		sockaddr_in addrin;  // 客户端地址信息
		// 循环接收客户端socket（通过进程间传递）
		while (m_epoll != -1) {  // 当epoll实例有效时
			// 从进程间接收客户端socket和地址
			ret = proc->RecvSocket(sock, &addrin);
			if (ret < 0 || (sock == 0))break;  // 接收失败或结束信号则退出循环

			// 创建客户端socket对象
			CSocketBase* pClient = new CSocket(sock);
			if (pClient == NULL)continue;  // 内存分配失败则继续下一次循环

			// 初始化客户端socket，使用接收到的地址信息，标记为IP类型
			ret = pClient->Init(CSockParam(&addrin, SOCK_ISIP));
			WARN_CONTINUE(ret);  // 初始化失败则输出警告并继续

			// 将客户端socket添加到epoll，监听事件（默认EPOLLIN）
			ret = m_epoll.Add(sock, EpollData((void*)pClient));
			// 若连接回调存在，则调用回调函数处理新连接
			if (m_connectedcallback) {
				(*m_connectedcallback)(pClient);
			}
			WARN_CONTINUE(ret);  // 添加epoll失败则输出警告并继续
		}
		return 0;
	}

private:
	// 连接回调函数实现，处理新客户端连接
	int Connected(CSocketBase* pClient) {
		return 0;  // 暂时为空实现
	}

	// 接收数据回调函数实现，处理客户端发送的数据
	int Received(CSocketBase* pClient, const Buffer& data) {
		return 0;  // 暂时为空实现
	}

private:
	// 线程池中的工作线程函数，处理epoll事件
	int ThreadFunc() {
		int ret = 0;
		EPEvents events;  // 存储epoll事件的容器
		// 循环处理epoll事件，直到epoll实例无效
		while (m_epoll != -1) {
			// 等待epoll事件，返回事件数量
			ssize_t size = m_epoll.WaitEvents(events);
			if (size < 0)break;  // 等待失败则退出循环

			if (size > 0) {  // 有事件发生
				// 遍历所有事件
				for (ssize_t i = 0; i < size; i++)
				{
					if (events[i].events & EPOLLERR) {  // 错误事件
						break;  // 退出循环
					}
					else if (events[i].events & EPOLLIN) {  // 可读事件
						// 从事件数据中获取客户端socket对象
						CSocketBase* pClient = (CSocketBase*)events[i].data.ptr;
						if (pClient) {  // 客户端对象有效
							Buffer data;  // 存储接收的数据
							// 接收客户端数据
							ret = pClient->Recv(data);
							WARN_CONTINUE(ret);  // 接收失败则输出警告并继续

							// 若接收回调存在，则调用回调处理数据
							if (m_recvcallback) {
								(*m_recvcallback)(pClient, data);
							}
						}
					}
				}
			}
		}
		return 0;
	}

private:
	CEpoll m_epoll;  // epoll实例，用于IO多路复用
	std::map<int, CSocketBase*> m_mapClients;  // 客户端socket映射表（描述符到对象）
	CThreadPool m_pool;  // 线程池，用于处理客户端事件
	unsigned m_count;  // 线程池大小和epoll容量
};