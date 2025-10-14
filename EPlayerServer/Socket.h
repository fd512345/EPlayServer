#pragma once  // 防止头文件被重复包含
#include <unistd.h>  // 包含Unix标准函数库（如close、read、write等）
#include <sys/socket.h>  // 包含套接字相关函数定义（如socket、bind等）
#include <sys/un.h>  // 包含UNIX域套接字地址结构定义
#include <netinet/in.h>  // 包含Internet域套接字地址结构定义（如sockaddr_in）
#include <arpa/inet.h>  // 包含IP地址转换函数（如inet_addr）
#include <string>  // 包含标准字符串类
#include <fcntl.h>  // 包含文件控制函数（如fcntl）
#include "Public.h"  // 包含项目公共头文件


enum SockAttr {  // 套接字属性枚举
	SOCK_ISSERVER = 1,// 是否为服务器 1表示是 0表示客户端
	SOCK_ISNONBLOCK = 2,// 是否为非阻塞 1表示非阻塞 0表示阻塞
	SOCK_ISUDP = 4,// 是否为UDP 1表示udp 0表示tcp
	SOCK_ISIP = 8,// 是否为IP协议 1表示IP协议 0表示本地套接字
	SOCK_ISREUSE = 16// 是否复用地址
};

class CSockParam {  // 套接字参数类，用于存储套接字初始化所需的参数
public:
	CSockParam() {  // 默认构造函数
		bzero(&addr_in, sizeof(addr_in));  // 初始化IPv4地址结构为0
		bzero(&addr_un, sizeof(addr_un));  // 初始化UNIX域地址结构为0
		port = -1;  // 端口初始化为-1（无效值）
		attr = 0;// 默认是客户端、阻塞、tcp
	}
	CSockParam(const Buffer& ip, short port, int attr) {  // 基于IP和端口的构造函数
		this->ip = ip;  // 保存IP地址
		this->port = port;  // 保存端口号
		this->attr = attr;  // 保存属性
		addr_in.sin_family = AF_INET;  // 设置地址族为IPv4
		addr_in.sin_port = htons(port);// 主机字节序端口转换为网络字节序（短整型）
		addr_in.sin_addr.s_addr = inet_addr(ip);  // 将字符串IP转换为网络字节序整数
	}
	CSockParam(const sockaddr_in* addrin, int attr) {  // 基于sockaddr_in的构造函数（此处原代码可能有误，未正确初始化ip和port）
		this->ip = ip;  // 赋值IP（原代码可能未正确设置，建议检查）
		this->port = port;  // 赋值端口（原代码可能未正确设置，建议检查）
		this->attr = attr;  // 保存属性
		memcpy(&addr_in, addrin, sizeof(addr_in));  // 复制地址结构
	}
	CSockParam(const Buffer& path, int attr) {  // 基于本地路径的构造函数（UNIX域套接字）
		ip = path;  // 保存路径（用ip成员存储）
		addr_un.sun_family = AF_UNIX;  // 设置地址族为UNIX域
		strcpy(addr_un.sun_path, path);  // 复制路径到UNIX域地址结构
		this->attr = attr;  // 保存属性
	}
	~CSockParam() {}  // 析构函数
	CSockParam(const CSockParam& param) {  // 拷贝构造函数
		ip = param.ip;  // 复制IP/路径
		port = param.port;  // 复制端口
		attr = param.attr;  // 复制属性
		memcpy(&addr_in, &param.addr_in, sizeof(addr_in));  // 复制IPv4地址结构
		memcpy(&addr_un, &param.addr_un, sizeof(addr_un));  // 复制UNIX域地址结构
	}
public:
	CSockParam& operator=(const CSockParam& param) {  // 赋值运算符重载
		if (this != &param) {  // 防止自赋值
			ip = param.ip;  // 复制IP/路径
			port = param.port;  // 复制端口
			attr = param.attr;  // 复制属性
			memcpy(&addr_in, &param.addr_in, sizeof(addr_in));  // 复制IPv4地址结构
			memcpy(&addr_un, &param.addr_un, sizeof(addr_un));  // 复制UNIX域地址结构
		}
		return *this;  // 返回自身引用
	}
	sockaddr* addrin() { return (sockaddr*)&addr_in; }  // 返回IPv4地址结构的sockaddr指针
	sockaddr* addrun() { return (sockaddr*)&addr_un; }  // 返回UNIX域地址结构的sockaddr指针
public:
	// 地址结构
	sockaddr_in addr_in;  // IPv4地址结构
	sockaddr_un addr_un;  // UNIX域地址结构
	// ip地址或本地路径
	Buffer ip;
	// 端口号
	short port;
	// 属性（参考SockAttr）
	int attr;
};

class CSocketBase  // 套接字基类，定义套接字的基本接口
{
public:
	CSocketBase() {  // 构造函数
		m_socket = -1;  // 套接字描述符初始化为-1（无效）
		m_status = 0;// 状态：0初始化未连接 1初始化完成 2已连接 3已经关闭
	}
	// 虚析构函数，确保子类析构时正确释放资源
	virtual ~CSocketBase() {
		Close();  // 关闭套接字
	}
public:
	// 功能：初始化套接字（服务器执行bind、listen；客户端执行连接准备）
	virtual int Init(const CSockParam& param) = 0;
	// 功能：建立连接（服务器执行accept；客户端执行connect；UDP用于数据收发准备）
	virtual int Link(CSocketBase** pClient = NULL) = 0;
	// 功能：发送数据
	virtual int Send(const Buffer& data) = 0;
	// 功能：接收数据
	virtual int Recv(Buffer& data) = 0;
	// 功能：关闭套接字，释放资源
	virtual int Close() {
		m_status = 3;  // 设置状态为已关闭
		if (m_socket != -1) {  // 如果套接字有效
			if ((m_param.attr & SOCK_ISSERVER) && // 若是服务器
				((m_param.attr & SOCK_ISIP) == 0))// 且非IP套接字（UNIX域）
				unlink(m_param.ip);  // 删除UNIX域套接字文件
			int fd = m_socket;  // 保存套接字描述符
			m_socket = -1;  // 标记为无效
			close(fd);  // 关闭套接字
		}
		return 0;
	};
	// 功能：转换为int类型，返回套接字描述符（非const版本）
	virtual operator int() { return m_socket; }
	// 功能：转换为int类型，返回套接字描述符（const版本）
	virtual operator int()const { return m_socket; }
	// 功能：转换为const sockaddr_in*，返回IPv4地址结构（const版本）
	virtual operator const sockaddr_in* ()const { return &m_param.addr_in; }
	// 功能：转换为sockaddr_in*，返回IPv4地址结构（非const版本）
	virtual operator sockaddr_in* () { return &m_param.addr_in; }
protected:
	// 套接字描述符，默认为-1（无效）
	int m_socket;
	// 状态：0初始化未连接 1初始化完成 2已连接 3已经关闭
	int m_status;
	// 初始化参数
	CSockParam m_param;
};

class CSocket  // 套接字实现类，继承自CSocketBase
	:public CSocketBase
{
public:
	CSocket() :CSocketBase() {}  // 构造函数，调用父类构造函数
	CSocket(int sock) :CSocketBase() {  // 基于已有套接字描述符的构造函数
		m_socket = sock;  // 初始化套接字描述符
	}
	// 析构函数，关闭套接字
	virtual ~CSocket() {
		Close();  // 关闭套接字
	}
public:
	// 功能：初始化套接字，根据参数创建套接字、设置属性（复用地址、非阻塞），服务器执行bind和listen
	virtual int Init(const CSockParam& param) {
		if (m_status != 0)return -1;  // 若状态不是未初始化，返回错误
		m_param = param;  // 保存初始化参数
		int type = (m_param.attr & SOCK_ISUDP) ? SOCK_DGRAM : SOCK_STREAM;  // 根据属性判断是UDP（SOCK_DGRAM）还是TCP（SOCK_STREAM）
		if (m_socket == -1) {  // 若套接字未创建
			if (param.attr & SOCK_ISIP)  // 若是IP套接字
				m_socket = socket(PF_INET, type, 0);  // 创建IPv4套接字
			else  // 否则是UNIX域套接字
				m_socket = socket(PF_LOCAL, type, 0);  // 创建UNIX域套接字
		}
		else
			m_status = 2;// 若套接字已存在（如accept返回的），设置状态为已连接
		if (m_socket == -1)return -2;  // 套接字创建失败，返回错误
		int ret = 0;
		if (m_param.attr & SOCK_ISREUSE) {  // 若需要复用地址
			int option = 1;
			// 设置SO_REUSEADDR选项，允许地址复用
			ret = setsockopt(m_socket, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));
			if (ret == -1)return -7;  // 设置失败，返回错误
		}
		if (m_param.attr & SOCK_ISSERVER) {  // 若是服务器
			if (param.attr & SOCK_ISIP)  // 若是IP套接字
				// 绑定IPv4地址和端口
				ret = bind(m_socket, m_param.addrin(), sizeof(sockaddr_in));
			else  // 若是UNIX域套接字
				// 绑定UNIX域路径
				ret = bind(m_socket, m_param.addrun(), sizeof(sockaddr_un));
			if (ret == -1) return -3;  // 绑定失败，返回错误
			// 监听连接（TCP服务器），最大等待队列长度32
			ret = listen(m_socket, 32);
			if (ret == -1)return -4;  // 监听失败，返回错误
		}
		if (m_param.attr & SOCK_ISNONBLOCK) {  // 若需要非阻塞模式
			int option = fcntl(m_socket, F_GETFL);  // 获取当前文件状态标志
			if (option == -1)return -5;  // 获取失败，返回错误
			option |= O_NONBLOCK;  // 设置非阻塞标志
			ret = fcntl(m_socket, F_SETFL, option);  // 应用新的文件状态标志
			if (ret == -1)return -6;  // 设置失败，返回错误
		}
		if (m_status == 0)  // 若初始状态为未初始化
			m_status = 1;  // 更新状态为初始化完成
		return 0;  // 初始化成功
	}
	// 功能：建立连接，服务器通过accept获取客户端套接字，客户端通过connect连接服务器
	virtual int Link(CSocketBase** pClient = NULL) {
		if (m_status <= 0 || (m_socket == -1))return -1;  // 若状态无效或套接字无效，返回错误
		int ret = 0;
		if (m_param.attr & SOCK_ISSERVER) {  // 若是服务器
			if (pClient == NULL)return -2;  // 若未提供客户端指针存储地址，返回错误
			CSockParam param;  // 客户端参数
			int fd = -1;  // 客户端套接字描述符
			socklen_t len = 0;  // 地址结构长度
			if (m_param.attr & SOCK_ISIP) {  // 若是IP套接字
				param.attr |= SOCK_ISIP;  // 设置客户端参数为IP类型
				len = sizeof(sockaddr_in);  // IPv4地址结构长度
				// 接受客户端连接，获取客户端套接字和地址
				fd = accept(m_socket, param.addrin(), &len);
			}
			else {  // 若是UNIX域套接字
				len = sizeof(sockaddr_un);  // UNIX域地址结构长度
				// 接受客户端连接，获取客户端套接字和地址
				fd = accept(m_socket, param.addrun(), &len);
			}
			if (fd == -1)return -3;  // 接受连接失败，返回错误
			*pClient = new CSocket(fd);  // 创建客户端套接字对象
			if (*pClient == NULL)return -4;  // 内存分配失败，返回错误
			// 初始化客户端套接字
			ret = (*pClient)->Init(param);
			if (ret != 0) {  // 初始化失败
				delete (*pClient);  // 释放客户端对象
				*pClient = NULL;  // 置空指针
				return -5;  // 返回错误
			}
		}
		else {  // 若是客户端
			if (m_param.attr & SOCK_ISIP)  // 若是IP套接字
				// 连接服务器（IPv4）
				ret = connect(m_socket, m_param.addrin(), sizeof(sockaddr_in));
			else  // 若是UNIX域套接字
				// 连接服务器（UNIX域）
				ret = connect(m_socket, m_param.addrun(), sizeof(sockaddr_un));
			if (ret != 0)return -6;  // 连接失败，返回错误
		}
		m_status = 2;  // 更新状态为已连接
		return 0;  // 连接成功
	}
	// 功能：发送数据，确保所有数据都被发送
	virtual int Send(const Buffer& data) {
		if (m_status < 2 || (m_socket == -1))return -1;  // 若未连接或套接字无效，返回错误
		ssize_t index = 0;  // 已发送数据索引
		// 循环发送，直到所有数据发送完成
		while (index < (ssize_t)data.size()) {
			// 发送剩余数据
			ssize_t len = write(m_socket, (char*)data + index, data.size() - index);
			if (len == 0)return -2;  // 发送长度为0，返回错误
			if (len < 0)return -3;  // 发送失败，返回错误
			index += len;  // 更新已发送索引
		}
		return 0;  // 发送成功
	}
	// 功能：接收数据，返回接收长度（>0成功，=0无数据，<0错误）
	virtual int Recv(Buffer& data) {
		if (m_status < 2 || (m_socket == -1))return -1;  // 若未连接或套接字无效，返回错误
		data.resize(1024 * 1024);  // 预设缓冲区大小为1MB
		// 读取数据
		ssize_t len = read(m_socket, data, data.size());
		if (len > 0) {  // 成功读取到数据
			data.resize(len);  // 调整缓冲区大小为实际接收长度
			return (int)len;// 返回接收长度
		}
		data.clear();  // 清空缓冲区
		if (len < 0) {  // 读取错误
			// 若为中断或非阻塞无数据，返回0表示无数据
			if (errno == EINTR || (errno == EAGAIN)) {
				data.clear();
				return 0;
			}
			return -2;// 其他错误，返回-2
		}
		return -3;// 连接关闭，返回-3
	}
	// 功能：关闭套接字，调用父类Close方法
	virtual int Close() {
		return CSocketBase::Close();
	}
};