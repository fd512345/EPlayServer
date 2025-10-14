#pragma once  // 防止防止头文件被重复包含
#include "Public.h"  // 包含公共头文件，提供通用定义和声明
#include "http_parser.h"  // 包含HTTP解析器相关头文件，提供HTTP解析所需结构体和函数
#include <map>  // 包含map容器头文件，用于存储键值对数据

class CHttpParser  // HTTP解析器类，用于解析HTTP请求或响应数据
{
private:
	http_parser m_parser;  // HTTP解析器核心结构体，存储解析状态等信息
	http_parser_settings m_settings;  // HTTP解析器设置结构体，存储各阶段回调函数
	std::map<Buffer, Buffer> m_HeaderValues;  // 存储HTTP头部字段与对应值的映射
	Buffer m_status;  // 存储HTTP状态信息（如响应状态行）
	Buffer m_url;  // 存储解析到的URL信息
	Buffer m_body;  // 存储解析到的HTTP消息体
	bool m_complete;  // 标记HTTP消息是否解析完成
	Buffer m_lastField;  // 存储上一个解析到的头部字段，用于关联头部值
public:
	CHttpParser();  // 构造函数，初始化HTTP解析器及相关成员
	~CHttpParser();  // 析构函数，释放资源（默认实现）
	CHttpParser(const CHttpParser& http);  // 拷贝构造函数，复制对象成员
	CHttpParser& operator=(const CHttpParser& http);  // 赋值运算符重载，实现对象赋值

public:
	// 解析HTTP数据，返回成功解析的字节数
	size_t Parser(const Buffer& data);
	// 获取HTTP请求方法（如GET、POST等），参考http_parser.h中的HTTP_METHOD_MAP
	unsigned Method() const { return m_parser.method; }
	// 获取HTTP头部字段与值的映射
	const std::map<Buffer, Buffer>& Headers() { return m_HeaderValues; }
	// 获取HTTP状态信息
	const Buffer& Status() const { return m_status; }
	// 获取解析到的URL
	const Buffer& Url() const { return m_url; }
	// 获取解析到的消息体
	const Buffer& Body() const { return m_body; }
	// 获取解析过程中的错误码
	unsigned Errno() const { return m_parser.http_errno; }

protected:
	// 静态回调函数，HTTP消息开始时调用，转发到成员函数
	static int OnMessageBegin(http_parser* parser);
	// 静态回调函数，解析到URL时调用，转发到成员函数
	static int OnUrl(http_parser* parser, const char* at, size_t length);
	// 静态回调函数，解析到状态时调用，转发到成员函数
	static int OnStatus(http_parser* parser, const char* at, size_t length);
	// 静态回调函数，解析到头部字段时调用，转发到成员函数
	static int OnHeaderField(http_parser* parser, const char* at, size_t length);
	// 静态回调函数，解析到头部值时调用，转发到成员函数
	static int OnHeaderValue(http_parser* parser, const char* at, size_t length);
	// 静态回调函数，头部解析完成时调用，转发到成员函数
	static int OnHeadersComplete(http_parser* parser);
	// 静态回调函数，解析到消息体时调用，转发到成员函数
	static int OnBody(http_parser* parser, const char* at, size_t length);
	// 静态回调函数，HTTP消息解析完成时调用，转发到成员函数
	static int OnMessageComplete(http_parser* parser);

	// 成员函数，处理HTTP消息开始事件，返回0表示成功
	int OnMessageBegin();
	// 成员函数，处理解析到的URL数据，将其存入m_url，返回0表示成功
	int OnUrl(const char* at, size_t length);
	// 成员函数，处理解析到的状态数据，将其存入m_status，返回0表示成功
	int OnStatus(const char* at, size_t length);
	// 成员函数，处理解析到的头部字段，将其存入m_lastField，返回0表示成功
	int OnHeaderField(const char* at, size_t length);
	// 成员函数，处理解析到的头部值，将其与m_lastField关联存储，返回0表示成功
	int OnHeaderValue(const char* at, size_t length);
	// 成员函数，处理头部解析完成事件，返回0表示成功
	int OnHeadersComplete();
	// 成员函数，处理解析到的消息体数据，将其存入m_body，返回0表示成功
	int OnBody(const char* at, size_t length);
	// 成员函数，处理HTTP消息解析完成事件，设置m_complete为true，返回0表示成功
	int OnMessageComplete();
};

class UrlParser  // URL解析器类，用于解析URL中的各部分（协议、主机、端口等）
{
public:
	UrlParser(const Buffer& url);  // 构造函数，接收URL并初始化
	~UrlParser() {}  // 析构函数，无特殊操作
	// 解析URL，提取协议、主机、端口、URI及参数，返回0表示成功
	int Parser();
	// 通过参数名获取URL中的参数值
	Buffer operator[](const Buffer& name)const;
	// 获取解析到的协议（如http、https）
	Buffer Protocol()const { return m_protocol; }
	// 获取解析到的主机名
	Buffer Host()const { return m_host; }
	// 获取解析到的端口（默认80）
	int Port()const { return m_port; }
	// 设置新的URL并重置相关成员
	void SetUrl(const Buffer& url);
	// 获取解析到的URI部分
	const Buffer Uri()const { return m_uri; }

private:
	Buffer m_url;  // 存储待解析的URL
	Buffer m_protocol;  // 存储解析到的协议
	Buffer m_host;  // 存储解析到的主机名
	Buffer m_uri;  // 存储解析到的URI
	int m_port;  // 存储解析到的端口
	std::map<Buffer, Buffer> m_values;  // 存储URL中的参数键值对
};