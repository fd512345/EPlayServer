#pragma once
#include <unistd.h>    // 包含Unix系统调用等相关函数声明，如进程控制、文件描述符操作等
#include <pthread.h>   // POSIX线程库头文件，提供线程创建、同步等线程相关函数接口
#include <fcntl.h>     // 文件控制操作头文件，包含文件打开、控制等相关函数，如open、fcntl等
#include "Function.h"  // 自定义的Function.h头文件，用于引入相关自定义功能
#include <map>		   // 包含C++标准库中的map容器定义的头文件，提供键值对存储功能
#include <signal.h>	   // 信号处理相关头文件，提供信号处理函数和常量定义，如signal、raise等

class CThread
{
public:
	CThread() {        // CThread类的默认构造函数
		m_function = NULL;  // 初始化成员变量m_function为NULL
		m_thread = 0;	// 初始化成员变量m_thread为~0（通常表示无效线程ID）
		m_bpaused = false; // 初始化成员变量m_bpaused为false，表示线程未暂停
	}
	template<typename _FUNCTION_, typename... _ARGS_>  // 模板声明，支持可变参数
	CThread(_FUNCTION_ func, _ARGS_... args)           // 带参数的构造函数，用于接收函数和其参数
		:m_function(new CFunction<_FUNCTION_, _ARGS_...>(func, args...))  // 初始化m_function，创建CFunction对象
	{
		m_thread = 0;	// 初始化成员变量m_thread为~0（通常表示无效线程ID）
		m_bpaused = false; // 初始化成员变量m_bpaused为false，表示线程未暂停
	}

	~CThread() {}  // 析构函数，此处为空实现

public:
	CThread(const CThread&) = delete;  // 删除拷贝构造函数，禁止对象拷贝
	CThread operator=(const CThread&) = delete;  // 删除赋值运算符，禁止对象赋值

public:
	template<typename _FUNCTION_, typename... _ARGS_>  // 模板声明，支持可变参数的函数类型和参数包
	int SetThreadFunc(_FUNCTION_ func, _ARGS_... args)  // 设置线程要执行的函数及参数
	{
		m_function = new CFunction<_FUNCTION_, _ARGS_...>(func, args...);  // 新建CFunction对象并赋值给m_function，用于封装函数和参数
		if (m_function == NULL) return -1;  // 如果m_function为NULL，返回-1，表示存在错误或未初始化完成
		return 0;  // 返回0表示成功
	}

	int Start() {
		pthread_attr_t attr;  // 定义线程属性结构体变量，用于设置线程的各种属性
		int ret = 0;  // 用于存储函数调用的返回值，判断函数是否执行成功
		ret = pthread_attr_init(&attr);  // 初始化线程属性结构体
		if (ret != 0) return -1;  // 若初始化失败，返回 -1 表示错误
		ret = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);  // 设置线程为分离状态，线程结束后资源自动回收
		if (ret != 0) return -2;  // 若设置分离状态失败，返回 -2
		ret = pthread_attr_setscope(&attr, PTHREAD_SCOPE_PROCESS);  // 设置线程作用域为进程内
		if (ret != 0) return -3;  // 若设置作用域失败，返回 -3
		ret = pthread_create(&m_thread, &attr, &CThread::ThreadEntry, this);  // 创建线程，指定线程入口函数为 CThread::ThreadEntry，传入当前对象指针 this
		if (ret != 0) return -4;  // 若线程创建失败，返回 -4
		m_mapThread[m_thread] = this;  // 将线程ID和当前对象指针存入静态映射表 m_mapThread，便于后续查找
		ret = pthread_attr_destroy(&attr);  // 销毁线程属性结构体，释放相关资源
		if (ret != 0) return -5;  // 若销毁线程属性失败，返回 -5
		return 0;  // 函数执行成功，返回 0
	}

	int Pause() {
		if (m_thread != 0) return -1;  // 若线程标识符m_thread非零（线程已存在），返回-1
		if (m_bpaused) {  // 若线程处于暂停状态（m_bpaused为true）
			m_bpaused = false;  // 将暂停标记置为false，即恢复运行
			return 0;  // 返回0表示操作成功
		}
		m_bpaused = true;  // 将暂停标记置为true，即暂停线程
		int ret = pthread_kill(m_thread, SIGUSR1);  // 向线程m_thread发送SIGUSR1信号
		if (ret != 0) {
			m_bpaused = false;  // 若发送信号失败，将暂停标记复原为false
			return -2;  // 若发送信号失败，返回-2		
		}
		return 0;  // 发送信号成功，返回0
	}

	int Stop() {
		if (m_thread != 0) {  // 判断线程标识符m_thread是否非零，即线程是否存在
			pthread_t thread = m_thread;  // 将当前线程标识符赋值给thread变量
			m_thread = 0;  // 将m_thread置为0，表示线程已被标记为停止
			timespec ts;  // 定义timespec结构体变量，用于设置超时时间
			ts.tv_sec = 0;  // 设置超时的秒数部分为0
			ts.tv_nsec = 100 * 1000000; //100ms  // 设置超时的纳秒数部分为100毫秒（100*1000000纳秒）
			int ret = pthread_timedjoin_np(thread, NULL, &ts);  // 尝试以超时方式等待线程thread结束
			if (ret == ETIMEDOUT) {  // 如果等待超时（返回值为ETIMEDOUT）
				pthread_detach(thread);  // 将线程设置为分离状态，线程结束后资源自动回收
				pthread_kill(thread, SIGUSR2);  // 向线程发送SIGUSR2信号，用于中断或通知线程
			}
		}
		return 0;  // 函数执行完毕，返回0表示成功
	}

	bool isValid() const { return m_thread == 0; }  // 常量成员函数，判断线程标识符m_thread是否为0，若为0返回true，否则返回false

private:
	//__stdcall  // 被注释的调用约定相关内容
	static void* ThreadEntry(void* arg) {
		CThread* thiz = (CThread*)arg;  // 将传入的void*参数转换为CThread*类型，获取当前线程所属的CThread对象指针
		struct sigaction act = { 0 };  // 定义sigaction结构体变量并初始化为0，用于设置信号处理动作
		sigemptyset(&act.sa_mask);  // 初始化信号集，将act的sa_mask信号集置为空，即不屏蔽任何信号
		act.sa_flags = SA_SIGINFO;  // 设置sa_flags为SA_SIGINFO，表示使用带有附加信息的信号处理函数
		act.sa_sigaction = &CThread::Sigaction;  // 指定信号处理函数为CThread类的Sigaction静态成员函数
		sigaction(SIGUSR1, &act, NULL);  // 为SIGUSR1信号设置处理动作act
		sigaction(SIGUSR2, &act, NULL);  // 为SIGUSR2信号设置处理动作act
		thiz->EnterThread();  // 调用当前CThread对象的EnterThread方法，执行线程的核心逻辑
		
		if (thiz->m_thread) thiz->m_thread = 0;  // 若thiz的m_thread成员非零，将其置为0
		pthread_t thread = pthread_self();//不是冗余，有可能被stop函数把m_thread给清零了  // 获取当前线程ID，注释说明这样做是因为m_thread可能被stop函数清零，所以直接获取自身线程ID更可靠
		auto it = m_mapThread.find(thread);  // 在m_mapThread中查找当前线程ID对应的项
		if (it != m_mapThread.end())  // 如果找到对应的项
			m_mapThread[thread] = NULL;  // 将当前线程ID对应的值设为NULL
		pthread_detach(thread);  // 将当前线程设置为分离状态，线程结束后资源自动回收
		pthread_exit(NULL);  // 线程退出，返回NULL
	}

	static void Sigaction(int signo, siginfo_t* info, void* context)
	{
		if (signo == SIGUSR1) {  // 判断信号是否为SIGUSR1
			pthread_t thread = pthread_self();  // 获取当前线程的线程ID
			auto it = m_mapThread.find(thread);  // 在m_mapThread中查找当前线程ID对应的CThread*
			if (it != m_mapThread.end()) {  // 如果找到对应的项
				if (it->second) {  // 如果对应的CThread*不为空
					while (it->second->m_bpaused) {  // 当线程处于暂停状态（m_bpaused为true）时循环
						if (it->second->m_thread == 0) {  // 如果线程标识符m_thread为0（线程已结束）
							pthread_exit(NULL);  // 线程退出，返回NULL
						}
						usleep(1000);//1ms  // 线程休眠1毫秒
					}
				}
			}
		}
		else if (signo == SIGUSR2) { //线程退出  // 判断信号是否为SIGUSR2，若为则执行线程退出逻辑
			pthread_exit(NULL);  // 调用pthread_exit函数，使当前线程退出，返回NULL
		}
	}

	void EnterThread() {//__thiscall  // 线程进入执行的方法，注释说明调用约定为__thiscall
		if (m_function != NULL) {  // 判断m_function是否非空，即是否有要执行的函数
			int ret = (*m_function)();  // 调用m_function指向的函数
			if (ret != 0) {  // 如果函数返回值不为0
				printf("%s(%d):[%s]ret = %d\n", __FILE__, __LINE__, __FUNCTION__);  // 打印包含文件名、行号、函数名以及返回值的信息
			}
		}
	}
private:
	CFunctionBase* m_function;  // 指向CFunctionBase类型的指针成员变量
	pthread_t m_thread;         // POSIX线程标识符
	bool m_bpaused; // true 表示暂停，false 表示运行中
	static std::map<pthread_t, CThread*> m_mapThread;  // 静态成员变量，用于存储 pthread_t 类型的线程 ID 与对应的 CThread* 类型的线程对象指针的映射关系
};