#pragma once
#include <unistd.h>// 包含 Unix 标准函数定义的头文件，提供如系统调用封装、符号常量等功能
#include <sys/epoll.h>// 包含 epoll 相关函数与数据结构定义的头文件，用于高效的 I/O 多路复用
#include <vector>// 包含 C++ 标准库中的向量容器定义的头文件，提供动态数组功能
#include <errno.h>// 包含错误号定义的头文件，提供对全局变量 errno 的访问，用于错误处理
#include <sys/signal.h>// 包含信号处理相关函数与常量定义的头文件，用于处理异步事件和信号
#include <memory.h>// 包含内存操作函数定义的头文件，提供如 memcpy、memset 等内存操作功能
#define EVENT_SIZE 128 // 定义常量 EVENT_SIZE，表示事件数组的大小

class EpollData  // 定义 EpollData 类，用于封装 epoll 相关数据
{
public:
	EpollData() { m_data.u64 = 0; }  // 默认构造函数，将 m_data 的 u64 成员初始化为 0
	EpollData(void* ptr) { m_data.ptr = ptr; }  // 构造函数，用 void* 指针初始化 m_data 的 ptr 成员
	explicit EpollData(int fd) { m_data.fd = fd; }  // 显式构造函数，用文件描述符 fd 初始化 m_data 的 fd 成员
	explicit EpollData(uint32_t u32) { m_data.u32 = u32; }  // 显式构造函数，用 32 位无符号整数 u32 初始化 m_data 的 u32 成员
	explicit EpollData(uint64_t u64) { m_data.u64 = u64; }  // 显式构造函数，用 64 位无符号整数 u64 初始化 m_data 的 u64 成员
	EpollData(const EpollData& data) { m_data.u64 = data.m_data.u64; }  // 拷贝构造函数，复制 data 的 m_data 的 u64 成员
public:
	EpollData& operator=(const EpollData& data) {  // 重载赋值运算符，处理 EpollData 类型的赋值
		if (this != &data)  // 防止自赋值
			m_data.u64 = data.m_data.u64;  // 复制数据
		return *this;  // 返回自身引用以支持链式赋值
	}
	EpollData& operator=(void* data) {  // 重载赋值运算符，处理 void* 类型的赋值
		m_data.ptr = data;  // 将 void* 赋值给 m_data 的 ptr 成员
		return *this;  // 返回自身引用以支持链式赋值
	}
	EpollData& operator=(int data) {  // 重载赋值运算符，处理 int 类型的赋值
		m_data.fd = data;  // 将 int 赋值给 m_data 的 fd 成员
		return *this;  // 返回自身引用以支持链式赋值
	}
	EpollData& operator=(uint32_t data) {  // 重载赋值运算符，处理 uint32_t 类型的赋值
		m_data.u32 = data;  // 将 uint32_t 赋值给 m_data 的 u32 成员
		return *this;  // 返回自身引用以支持链式赋值
	}
	EpollData& operator=(uint64_t data) {  // 重载赋值运算符，处理 uint64_t 类型的赋值
		m_data.u64 = data;  // 将 uint64_t 赋值给 m_data 的 u64 成员
		return *this;  // 返回自身引用以支持链式赋值
	}
	operator epoll_data_t() { return m_data; }  // 类型转换运算符重载，将 EpollData 对象转换为 epoll_data_t 类型并返回 m_data
	operator epoll_data_t ()const { return m_data; }  // 常量版本的类型转换运算符重载，功能同上
	operator epoll_data_t* () { return &m_data; }  // 常量版本的类型转换运算符重载，功能同上
	operator const epoll_data_t* () const { return &m_data; }  // 常量版本的类型转换运算符重载，功能同上
private:
	epoll_data_t m_data;  // 存储 epoll 相关数据的成员变量
};

using EPEvents = std::vector<epoll_event>;  // 类型别名，EPEvents 为 epoll_event 类型的 vector 容器

class CEpoll  // 定义一个封装epoll功能的CEpoll类
{
public:
	CEpoll() {  // CEpoll 类的构造函数
		m_epoll = -1;  // 初始化 epoll 文件描述符为 -1，表示未初始化
	}
	~CEpoll() {  // CEpoll 类的析构函数
		Close();  // 调用 Close 方法关闭 epoll 实例，释放资源
	}
public:
	CEpoll(const CEpoll&) = delete;  // 禁用拷贝构造函数
	CEpoll& operator=(const CEpoll&) = delete;  // 禁用禁用赋值运算符
public:
	operator int()const { return m_epoll; }  // 类型转换运算符重载，返回epoll文件描述符
public:
	int Create(unsigned count) {  // 创建 epoll 实例的成员函数，参数 count 为预期最大事件数
		if (m_epoll != -1) return -1;  // 若 epoll 实例已创建（m_epoll 不为 -1），返回 -1 表示错误
		m_epoll = epoll_create(count);  // 调用 epoll_create 系统调用创建 epoll 实例，返回文件描述符存入 m_epoll
		if (m_epoll == -1) return -2;  // 若创建失败（返回 -1），返回 -2 表示错误
		return 0;  // 创建成功，返回 0
	}
	//小于0表示错误 等于0表示没有事情发生 大于0表示成功拿到事件
	ssize_t WaitEvents(EPEvents& events, int timeout = 10) {  // 等待 epoll 事件的成员函数，events 用于存储事件，timeout 为超时时间（默认10）
		if (m_epoll == -1) return -1;  // 若 epoll 实例未创建，返回 -1 表示错误
		EPEvents evs(EVENT_SIZE);  // 创建临时事件容器 evs，初始大小为 EVENT_SIZE
		int ret = epoll_wait(m_epoll, evs.data(), (int)evs.size(), timeout);  // 调用 epoll_wait 等待事件，结果存入 ret
		if (ret == -1) {  // 若 epoll_wait 调用失败（返回 -1）
			if ((errno == EINTR) || (errno == EAGAIN)) {  // 若错误为被信号中断（EINTR）或资源暂时不可用（EAGAIN）
				return 0;  // 返回 0 表示无事件发生
			}
			return -2;  // 其他错误返回 -2
		}
		if (ret > (int)evs.size()) {  // 若返回的事件数超过 evs 初始大小
			events.resize(ret);  // 调整 evs 大小以容纳所有事件
		}
		memcpy(events.data(), evs.data(), sizeof(epoll_event) * ret);  // 将 evs 中的事件复制到传入的 events 中
		return ret;  // 返回事件数量
	}
	int Add(int fd, const EpollData& data = EpollData((void*)0), uint32_t events = EPOLLIN) {  // 向epoll实例添加文件描述符及事件的成员函数
		if (m_epoll == -1) return -1;  // 若epoll实例未创建，返回-1表示错误
		epoll_event ev = { events, data };  // 构造epoll_event结构体，设置事件类型和关联数据
		int ret = epoll_ctl(m_epoll, EPOLL_CTL_ADD, fd, &ev);  // 调用epoll_ctl添加文件描述符fd及事件
		if (ret == -1) return -2;  // 若添加失败，返回-2
		return 0;  // 添加成功，返回0
	}
	int Modify(int fd, uint32_t events, const EpollData& data = EpollData((void*)0)) {  // 修改epoll实例中文件描述符关联事件的成员函数
		if (m_epoll == -1) return -1;  // 若epoll实例未创建，返回-1表示错误
		epoll_event ev = { events, data };  // 构造epoll_event结构体，设置新的事件类型和关联数据
		int ret = epoll_ctl(m_epoll, EPOLL_CTL_MOD, fd, &ev);  // 调用epoll_ctl修改文件描述符fd的事件
		if (ret == -1) return -2;  // 若修改失败，返回-2
		return 0;  // 修改成功，返回0
	}
	int Del(int fd)  // 从epoll实例中删除文件描述符的函数声明
	{
		if (m_epoll == -1) return -1;  // 若epoll实例未创建，返回-1表示错误
		int ret = epoll_ctl(m_epoll, EPOLL_CTL_DEL, fd, NULL);  // 调用epoll_ctl修改文件描述符fd的事件
		if (ret == -1) return -2;  // 若修改失败，返回-2
		return 0;  // 修改成功，返回0

	}
	void Close() {  // 关闭 epoll 实例的成员函数
		if (m_epoll != -1) {  // 若 epoll 实例已创建（文件描述符有效）
			int fd = m_epoll;  // 保存 epoll 文件描述符到临时变量 fd
			m_epoll = -1;  // 将 m_epoll 置为 -1，表示已关闭
			close(fd);  // 调用 close 关闭 epoll 文件描述符，释放资源
		}
	}
private:
	int m_epoll;  // 存储epoll实例的文件描述符
};
