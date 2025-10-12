#pragma once  // 防止头文件重复包含
#include <unistd.h>       // 包含UNIX标准函数（如close、read、write等）
#include <sys/socket.h>   // 包含socket相关系统调用（如socket、bind、accept等）
#include <sys/un.h>       // 包含UNIX域套接字结构体（sockaddr_un）
#include <netinet/in.h>   // 包含Internet域套接字结构体（sockaddr_in）
#include <arpa/inet.h>    // 包含IP地址转换函数（如inet_addr）
#include <string>         // 包含string类
#include <fcntl.h>        // 包含文件控制函数（如fcntl设置非阻塞）

// 缓冲区类，继承自std::string，增强指针转换功能
class Buffer :public std::string
{
public:
    Buffer() :std::string() {}  // 默认构造函数
    Buffer(size_t size) :std::string() { resize(size); }  // 初始化指定大小的缓冲区
    Buffer(const std::string& str) :std::string(str) {}  // 从std::string构造
    Buffer(const char* str) :std::string(str) {}  // 从C字符串构造
    operator char* () { return (char*)c_str(); }  // 转换为char*（非const）
    operator char* () const { return (char*)c_str(); }  // 转换为char*（const版本）
    operator const char* () const { return c_str(); }  // 转换为const char*
};

// 套接字属性枚举
enum SockAttr {
    SOCK_ISSERVER = 1,    // 是否为服务器（1：是，0：否）
    SOCK_ISNONBLOCK = 2,  // 是否非阻塞（1：非阻塞，0：阻塞）
    SOCK_ISUDP = 4,       // 是否为UDP（1：UDP，0：TCP）
    SOCK_ISIP = 8,        // 是否为IP协议（1：IP，0：UNIX域套接字）
};

// 套接字参数类，封装套接字初始化所需的所有信息
class CSockParam {
public:
    CSockParam() {  // 默认构造函数
        bzero(&addr_in, sizeof(addr_in));  // 清零IPv4地址结构体
        bzero(&addr_un, sizeof(addr_un));  // 清零UNIX域地址结构体
        port = -1;  // 端口号初始化为无效值
        attr = 0;   // 属性初始化为默认（客户端、阻塞、TCP、UNIX域）
    }

    // 构造函数（IP套接字）
    CSockParam(const Buffer& ip, short port, int attr) {
        this->ip = ip;
        this->port = port;
        this->attr = attr;
        addr_in.sin_family = AF_INET;       // 设置地址族为IPv4
        addr_in.sin_port = port;            // 设置端口号
        addr_in.sin_addr.s_addr = inet_addr(ip);  // 设置IP地址
    }

    // 构造函数（从已有的sockaddr_in初始化）
    CSockParam(const sockaddr_in* addrin, int attr) {
        this->ip = ip;
        this->port = port;
        this->attr = attr;
        memcpy(&addr_in, addrin, sizeof(addr_in));  // 复制地址信息
    }

    // 构造函数（UNIX域套接字）
    CSockParam(const Buffer& path, int attr) {
        ip = path;  // UNIX域套接字用路径作为标识
        addr_un.sun_family = AF_UNIX;  // 设置地址族为UNIX域
        strcpy(addr_un.sun_path, path);  // 设置套接字文件路径
        this->attr = attr;
    }

    ~CSockParam() {}  // 析构函数（空实现）

    // 拷贝构造函数
    CSockParam(const CSockParam& param) {
        ip = param.ip;
        port = param.port;
        attr = param.attr;
        memcpy(&addr_in, &param.addr_in, sizeof(addr_in));  // 复制IPv4地址
        memcpy(&addr_un, &param.addr_un, sizeof(addr_un));  // 复制UNIX域地址
    }

public:
    // 赋值运算符重载
    CSockParam& operator=(const CSockParam& param) {
        if (this != &param) {  // 防止自赋值
            ip = param.ip;
            port = param.port;
            attr = param.attr;
            memcpy(&addr_in, &param.addr_in, sizeof(addr_in));
            memcpy(&addr_un, &param.addr_un, sizeof(addr_un));
        }
        return *this;
    }

    // 返回IPv4地址结构体指针（转换为sockaddr*）
    sockaddr* addrin() { return (sockaddr*)&addr_in; }
    // 返回UNIX域地址结构体指针（转换为sockaddr*）
    sockaddr* addrun() { return (sockaddr*)&addr_un; }

public:
    sockaddr_in addr_in;  // IPv4地址结构体
    sockaddr_un addr_un;  // UNIX域地址结构体
    Buffer ip;            // IP地址或UNIX域套接字路径
    short port;           // 端口号（仅IP套接字有效）
    int attr;             // 套接字属性（组合SockAttr枚举）
};

// 套接字基类，定义套接字操作的接口
class CSocketBase
{
public:
    CSocketBase() {
        m_socket = -1;  // 套接字描述符初始化为无效值
        m_status = 0;   // 状态：0-未初始化，1-已初始化，2-已连接，3-已关闭
    }

    // 虚析构函数，确保子类析构时正确释放资源
    virtual ~CSocketBase() {
        Close();  // 关闭套接字
    }

public:
    // 初始化套接字（纯虚函数，子类实现）
    // 服务器：创建、绑定、监听；客户端：创建
    virtual int Init(const CSockParam& param) = 0;

    // 建立连接（纯虚函数，子类实现）
    // 服务器：accept客户端连接；客户端：connect到服务器
    virtual int Link(CSocketBase** pClient = NULL) = 0;

    // 发送数据（纯虚函数，子类实现）
    virtual int Send(const Buffer& data) = 0;

    // 接收数据（纯虚函数，子类实现）
    virtual int Recv(Buffer& data) = 0;

    // 关闭套接字
    virtual int Close() {
        m_status = 3;  // 标记为已关闭状态
        if (m_socket != -1) {  // 如果套接字有效
            // 若为UNIX域服务器套接字，删除套接字文件
            if ((m_param.attr & SOCK_ISSERVER) && ((m_param.attr & SOCK_ISIP) == 0))
                unlink(m_param.ip);  // 删除UNIX域套接字文件
            int fd = m_socket;
            m_socket = -1;  // 标记为无效
            close(fd);      // 关闭描述符
        }
        return 0;
    };

    // 转换为int（返回套接字描述符）
    virtual operator int() { return m_socket; }
    virtual operator int()const { return m_socket; }

    // 转换为sockaddr_in*（返回IPv4地址）
    virtual operator const sockaddr_in* ()const { return &m_param.addr_in; }
    virtual operator sockaddr_in* () { return &m_param.addr_in; }

protected:
    int m_socket;       // 套接字描述符（默认-1表示无效）
    int m_status;       // 状态：0-未初始化，1-已初始化，2-已连接，3-已关闭
    CSockParam m_param; // 套接字参数
};

// 套接字实现类，继承自CSocketBase
class CSocket : public CSocketBase
{
public:
    CSocket() :CSocketBase() {}  // 默认构造函数

    // 从已有描述符构造套接字
    CSocket(int sock) :CSocketBase() {
        m_socket = sock;
    }

    // 析构函数
    virtual ~CSocket() {
        Close();  // 关闭套接字
    }

public:
    // 初始化套接字
    virtual int Init(const CSockParam& param) {
        if (m_status != 0)return -1;  // 已初始化则返回错误
        m_param = param;  // 保存参数

        // 确定套接字类型（UDP/TCP）
        int type = (m_param.attr & SOCK_ISUDP) ? SOCK_DGRAM : SOCK_STREAM;

        // 创建套接字（若尚未创建）
        if (m_socket == -1) {
            if (param.attr & SOCK_ISIP)
                m_socket = socket(PF_INET, type, 0);  // IP套接字
            else
                m_socket = socket(PF_LOCAL, type, 0);  // UNIX域套接字
        }
        else {
            m_status = 2;  // 若已有描述符（如accept返回的），标记为已连接
        }

        if (m_socket == -1)return -2;  // 创建失败

        int ret = 0;
        // 服务器端操作：绑定和监听
        if (m_param.attr & SOCK_ISSERVER) {
            if (param.attr & SOCK_ISIP)
                // IP服务器绑定到指定地址和端口
                ret = bind(m_socket, m_param.addrin(), sizeof(sockaddr_in));
            else
                // UNIX域服务器绑定到指定路径
                ret = bind(m_socket, m_param.addrun(), sizeof(sockaddr_un));
            if (ret == -1) return -3;  // 绑定失败

            ret = listen(m_socket, 32);  // 监听，最大排队连接数32
            if (ret == -1)return -4;     // 监听失败
        }

        // 设置非阻塞模式
        if (m_param.attr & SOCK_ISNONBLOCK) {
            int option = fcntl(m_socket, F_GETFL);  // 获取当前文件状态标志
            if (option == -1)return -5;             // 获取失败
            option |= O_NONBLOCK;                   // 添加非阻塞标志
            ret = fcntl(m_socket, F_SETFL, option); // 设置标志
            if (ret == -1)return -6;                // 设置失败
        }

        if (m_status == 0)
            m_status = 1;  // 标记为已初始化
        return 0;
    }

    // 建立连接（服务器accept/客户端connect）
    virtual int Link(CSocketBase** pClient = NULL) {
        if (m_status <= 0 || (m_socket == -1))return -1;  // 未初始化或无效描述符

        int ret = 0;
        if (m_param.attr & SOCK_ISSERVER) {  // 服务器端：accept客户端
            if (pClient == NULL)return -2;   // 需传入客户端指针的指针

            CSockParam param;  // 客户端地址参数
            int fd = -1;
            socklen_t len = 0;

            if (m_param.attr & SOCK_ISIP) {  // IP服务器
                param.attr |= SOCK_ISIP;
                len = sizeof(sockaddr_in);
                fd = accept(m_socket, param.addrin(), &len);  // 接受连接
            }
            else {  // UNIX域服务器
                len = sizeof(sockaddr_un);
                fd = accept(m_socket, param.addrun(), &len);  // 接受连接
            }

            if (fd == -1)return -3;  // accept失败

            *pClient = new CSocket(fd);  // 创建客户端套接字对象
            if (*pClient == NULL)return -4;  // 内存分配失败

            // 初始化客户端套接字
            ret = (*pClient)->Init(param);
            if (ret != 0) {
                delete (*pClient);
                *pClient = NULL;
                return -5;  // 初始化失败
            }
        }
        else {  // 客户端：connect到服务器
            if (m_param.attr & SOCK_ISIP)
                ret = connect(m_socket, m_param.addrin(), sizeof(sockaddr_in));
            else
                ret = connect(m_socket, m_param.addrun(), sizeof(sockaddr_un));
            if (ret != 0)return -6;  // 连接失败
        }

        m_status = 2;  // 标记为已连接
        return 0;
    }

    // 发送数据
    virtual int Send(const Buffer& data) {
        if (m_status < 2 || (m_socket == -1))return -1;  // 未连接或无效描述符

        ssize_t index = 0;
        // 循环发送所有数据（处理部分发送的情况）
        while (index < (ssize_t)data.size()) {
            ssize_t len = write(m_socket, (char*)data + index, data.size() - index);
            if (len == 0)return -2;   // 写入0字节（异常）
            if (len < 0)return -3;    // 写入失败
            index += len;  // 累加已发送长度
        }
        return 0;
    }

    // 接收数据
    virtual int Recv(Buffer& data) {
        if (m_status < 2 || (m_socket == -1))return -1;  // 未连接或无效描述符

        // 读取数据（最多读取data的当前容量）
        ssize_t len = read(m_socket, data, data.size());
        if (len > 0) {
            data.resize(len);  // 调整缓冲区大小为实际接收长度
            return (int)len;   // 返回接收的字节数
        }
        if (len < 0) {
            // 非阻塞模式下无数据或被信号中断，返回0（表示暂时无数据）
            if (errno == EINTR || (errno == EAGAIN)) {
                data.clear();
                return 0;
            }
            return -2;  // 其他错误
        }
        return -3;  // len=0，表示连接关闭
    }

    // 关闭套接字（复用基类实现）
    virtual int Close() {
        return CSocketBase::Close();
    }
};