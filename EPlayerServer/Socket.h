#pragma once
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string>
#include <fcntl.h>

class Buffer : public std::string
{
public:
	Buffer() : std::string() {}  // 默认构造函数，调用 std::string 的默认构造
	Buffer(size_t size) : std::string() { resize(size); }  // 带大小参数的构造函数，创建指定大小的 Buffer 并调整容量
	Buffer(const std::string& str) :std::string(str) {}  // Buffer类的构造函数，通过初始化列表调用std::string的构造函数，将传入的std::string对象str作为初始值，构造Buffer对象（Buffer类继承自std::string）
	Buffer(const char* str) :std::string(str) {}  // Buffer类的构造函数，通过初始化列表调用std::string的构造函数，将传入的const char*类型的字符串str作为初始值，构造Buffer对象（Buffer类继承自std::string）
	operator char* () { return (char*)c_str(); }  // 类型转换运算符重载，将 Buffer 转换为 char*
	operator char* () const { return (char*)c_str(); }  // 常量版本的类型转换运算符重载，将常量 Buffer 转换为 char*
	operator const char* () const { return c_str(); }  // 常量版本的类型转换运算符重载，将常量 Buffer 转换为 const char*
};

enum SockAttr {
	SOCK_ISSERVER = 1, // 是否服务器 1表示是 0表示客户端
	SOCK_ISNONBLOCK = 2,  // 是否阻塞 1表示非阻塞 0表示阻塞
	SOCK_ISUDP = 4, // 是否为UDP 1表示udp 0表示tcp
};

class CSockParam {
public:
	CSockParam()   // 默认构造函数
	{
		bzero(&addr_in, sizeof(addr_in));  // 将 addr_in 结构体的所有字节清零
		bzero(&addr_un, sizeof(addr_un));  // 将 addr_un 结构体的所有字节清零
		port = -1;  // 初始化端口号为 -1
		attr = 0;   // 初始化属性为 0 默认是客户端 阻塞 TCP
	}
	~CSockParam() {}  // 析构函数
	CSockParam(const Buffer& ip, short port, int attr) {
		this->ip = ip;  // 赋值 IP 地址
		this->port = port;  // 赋值端口号
		this->attr = attr;  // 赋值属性
		addr_in.sin_family = AF_INET;  // 设置地址族为 IPv4
		addr_in.sin_port = port;  // 设置端口号
		addr_in.sin_addr.s_addr = inet_addr(ip);  // 将 IP 字符串转换为网络字节序的地址并设置
	}
	CSockParam(const Buffer& path, int attr) {
		ip = path;  // 将路径赋值给 ip 成员
		addr_un.sun_family = AF_UNIX;  // 设置地址族为 UNIX 域套接字
		strcpy(addr_un.sun_path, path);  // 复制路径到 UNIX 域套接字地址的路径成员
		this->attr = attr;  // 赋值属性
	}
	CSockParam(const CSockParam& param) {
		ip = param.ip;  // 复制 IP 地址
		port = param.port;  // 复制端口号
		attr = param.attr;  // 复制属性
		memcpy(&addr_in, &param.addr_in, sizeof(addr_in));  // 复制 IPv4 套接字地址结构体
		memcpy(&addr_un, &param.addr_un, sizeof(addr_un));  // 复制 Unix 域套接字地址结构体
	}
public:
	CSockParam& operator=(const CSockParam& param) {  // 赋值运算符重载
		if (this != &param) {  // 防止自赋值
			ip = param.ip;  // 复制 IP 地址
			port = param.port;  // 复制端口号
			attr = param.attr;  // 复制属性
			memcpy(&addr_in, &param.addr_in, sizeof(addr_in));  // 复制 IPv4 套接字地址结构体
			memcpy(&addr_un, &param.addr_un, sizeof(addr_un));  // 复制 Unix 域套接字地址结构体
		}
		return *this;  // 返回自身引用以支持链式赋值
	}
	sockaddr* addrin() { return (sockaddr*)&addr_in; }  // 返回转换为 sockaddr* 类型的 addr_in 地址
	sockaddr* addrun() { return (sockaddr*)&addr_un; }  // 返回转换为 sockaddr* 类型的 addr_un 地址
public:
	//地址
	sockaddr_in addr_in;  // IPv4 套接字地址结构体
	sockaddr_un addr_un;  // Unix 域套接字地址结构体
	//ip
	Buffer ip;  // 存储 IP 地址的 Buffer 对象
	//端口
	short port;  // 端口号
	//是否阻塞
	int attr;  // 用于标识是否阻塞等属性
};

class CSocketBase
{
public:
	CSocketBase() {
		m_socket = -1;  // 初始化套接字描述符为 -1，表示未创建套接字
		m_status = 0;   // 初始化状态为 0（表示初始化未完成等含义）
	}
	//传递析构操作
	virtual ~CSocketBase() {
		m_status = 3;  // 设置状态为 3（已关闭）
		if (m_socket != -1) {  // 若套接字描述符有效（非-1）
			int fd = m_socket;  // 保存套接字描述符到临时变量 fd
			m_socket = -1;  // 将套接字描述符置为 -1，表示已关闭
			close(fd);  // 调用 close 关闭套接字，释放资源
		}
	}
public:
	//初始化 服务器 套接字创建、bind、listen  客户端 套接字创建
	virtual int Init(const CSockParam& param) = 0;
	//连接 服务器 accept 客户端 connect  对于udp这里可以忽略
	virtual int Link(CSocketBase** pClient = NULL) = 0;
	//发送数据
	virtual int Send(const Buffer& data) = 0;
	//接收数据
	virtual int Recv(Buffer& data) = 0;
	//关闭连接
	virtual int Close() = 0;
protected:
	//套接字描述符，默认是-1
	int m_socket;
	//状态 0初始化未完成 1初始化完成 2连接完成 3已经关闭
	int m_status;
	//初始化参数
	CSockParam m_param;
};

class CLocalSocket : public CSocketBase  // CLocalSocket 类，公有继承自 CSocketBase
{
public:
	CLocalSocket() :CSocketBase() {}
	CLocalSocket(int sock) :CSocketBase() {
		m_socket = sock;  // 使用传入的套接字描述符初始化 m_socket
	}
	//传递析构操作
	virtual ~CLocalSocket() {
		Close();
	}
public:
	//初始化 服务器 套接字创建、bind、listen  客户端 套接字创建
	virtual int Init(const CSockParam& param) {
		if (m_status != 0) return -1;  // 若套接字已存在或状态非初始化未完成，返回错误
		m_param = param;  // 保存参数
		int type = (m_param.attr & SOCK_ISUDP) ? SOCK_DGRAM : SOCK_STREAM;  // 根据属性确定套接字类型（UDP 或 TCP）
		if (m_socket == -1)
			m_socket = socket(PF_LOCAL, type, 0);  // 创建本地套接字
		if (m_socket == -1) return -2;  // 若创建失败，返回错误
		int ret = 0;
		if (m_param.attr & SOCK_ISSERVER) {
			ret = bind(m_socket, m_param.addrun(), sizeof(sockaddr_un));  // 绑定套接字到 Unix 域地址
			if (ret == -1) return -3;  // 绑定失败返回 -3
			ret = listen(m_socket, 32);  // 开始监听，最大等待连接数 32
			if (ret == -1) return -4;  // 监听失败返回 -4
		}
		if (m_param.attr & SOCK_ISNONBLOCK) {  // 若设置为非阻塞模式
			int option = fcntl(m_socket, F_GETFL);  // 获取套接字的文件状态标志
			if (option == -1) return -5;  // 获取失败返回 -5
			option |= O_NONBLOCK;  // 设置非阻塞标志
			ret = fcntl(m_socket, F_SETFL, option);  // 设置套接字的文件状态标志
			if (ret == -1) return -6;  // 设置失败返回 -6
		}
		m_status = 1;  // 设置状态为 1（初始化完成）
		return 0;  // 初始化成功，返回 0
	}
	//连接 服务器 accept 客户端 connect  对于udp这里可以忽略
	virtual int Link(CSocketBase** pClient = NULL) {
		if (m_status <= 0 || (m_socket == -1)) return -1;  // 若状态无效或套接字未创建，返回错误
		int ret = 0;
		if (m_param.attr & SOCK_ISSERVER) {  // 若为服务器端
			if (pClient == NULL) return -2;  // 客户端指针为空，返回错误
			CSockParam param;
			socklen_t len = sizeof(sockaddr_un);
			int fd = accept(m_socket, param.addrun(), &len);  // 接受客户端连接
			if (fd == -1) return -3;  // 接受连接失败，返回错误
			*pClient = new CLocalSocket(fd);  // 创建新的 CLocalSocket 实例处理客户端连接
			if (*pClient == NULL) return -4;  // 实例创建失败，返回错误
			ret = (*pClient)->Init(param);  // 初始化客户端套接字
			if (ret != 0) {  // 初始化失败
				delete (*pClient);  // 删除实例
				*pClient = NULL;
				return -5;  // 返回错误
			}
		}
		else {
			ret = connect(m_socket, m_param.addrun(), sizeof(sockaddr_un));  // 客户端连接到 Unix 域套接字地址
			if (ret != 0) return -6;  // 连接失败返回 -6
		}
		m_status = 2;  // 设置状态为 2（连接完成）
		return 0;  // 连接成功，返回 0
	}	
	//发送数据
	virtual int Send(const Buffer& data) {
		if (m_status < 2 || (m_socket == -1)) return -1;  // 状态无效或套接字未连接，返回错误
		ssize_t index = 0;
		while (index < (ssize_t)data.size()) {  // 循环发送数据，直到全部发送
			ssize_t len = write(m_socket, (char*)data + index, data.size() - index);  // 写入数据到套接字
			if (len == 0) return -2;  // 发送长度为 0，返回错误
			if (len < 0) return -3;  // 发送失败，返回错误
			index += len;  // 更新已发送数据的索引
		}
		return 0;  // 发送成功，返回 0
	}
	//接收数据 大于零，表示接收成功 小于 表示失败 等于0 表示没有收到数据，但没有错误
	virtual int Recv(Buffer& data) {
		if (m_status < 2 || (m_socket == -1)) return -1;  // 状态无效或套接字未连接，返回错误
		ssize_t len = read(m_socket, data, data.size());  // 从套接字读取数据
		if (len > 0) {  // 成功读取到数据
			data.resize(len);  // 调整 Buffer 大小为实际读取长度
			return (int)len;  // 返回读取到的数据长度（接收成功）
		}
		if (len < 0) {  // 读取错误
			if (errno == EINTR || (errno == EAGAIN)) {  // 系统调用被中断或资源暂时不可用
				data.clear();  // 清空 Buffer
				return 0;  // 没有收到数据，但没有错误
			}
			return -2;  // 发送错误（实际是读取错误，这里按代码逻辑返回）
		}
		return -3;  // 套接字被关闭
	}	//关闭连接
	virtual int Close()
	{
		return CSocketBase::Close();
	}
};