#include "HttpParser.h"  // 包含HttpParser类的头文件

// CHttpParser类的默认构造函数，初始化HTTP解析器相关成员变量
CHttpParser::CHttpParser()
{
	m_complete = false;  // 初始化解析完成标志为false
	memset(&m_parser, 0, sizeof(m_parser));  // 清空http_parser结构体
	m_parser.data = this;  // 将当前对象指针存入解析器的用户数据字段
	http_parser_init(&m_parser, HTTP_REQUEST);  // 初始化HTTP请求解析器
	memset(&m_settings, 0, sizeof(m_settings));  // 清空http_parser_settings结构体
	// 设置HTTP解析各阶段的回调函数
	m_settings.on_message_begin = &CHttpParser::OnMessageBegin;  // 消息开始回调
	m_settings.on_url = &CHttpParser::OnUrl;  // URL解析回调
	m_settings.on_status = &CHttpParser::OnStatus;  // 状态解析回调
	m_settings.on_header_field = &CHttpParser::OnHeaderField;  // 头部字段解析回调
	m_settings.on_header_value = &CHttpParser::OnHeaderValue;  // 头部值解析回调
	m_settings.on_headers_complete = &CHttpParser::OnHeadersComplete;  // 头部解析完成回调
	m_settings.on_body = &CHttpParser::OnBody;  // 消息体解析回调
	m_settings.on_message_complete = &CHttpParser::OnMessageComplete;  // 消息解析完成回调
}

// CHttpParser类的析构函数，无特殊操作
CHttpParser::~CHttpParser()
{
}

// CHttpParser类的拷贝构造函数，复制成员变量并修正解析器的用户数据指针
CHttpParser::CHttpParser(const CHttpParser& http)
{
	memcpy(&m_parser, &http.m_parser, sizeof(m_parser));  // 复制http_parser结构体
	m_parser.data = this;  // 将用户数据指针指向当前对象
	memcpy(&m_settings, &http.m_settings, sizeof(m_settings));  // 复制回调设置结构体
	m_status = http.m_status;  // 复制状态信息
	m_url = http.m_url;  // 复制URL信息
	m_body = http.m_body;  // 复制消息体
	m_complete = http.m_complete;  // 复制解析完成标志
	m_lastField = http.m_lastField;  // 复制最后一个头部字段
}

// CHttpParser类的赋值运算符重载，实现成员变量的赋值并修正解析器用户数据指针
CHttpParser& CHttpParser::operator=(const CHttpParser& http)
{
	if (this != &http) {  // 避免自我赋值
		memcpy(&m_parser, &http.m_parser, sizeof(m_parser));  // 复制http_parser结构体
		m_parser.data = this;  // 将用户数据指针指向当前对象
		memcpy(&m_settings, &http.m_settings, sizeof(m_settings));  // 复制回调设置结构体
		m_status = http.m_status;  // 复制状态信息
		m_url = http.m_url;  // 复制URL信息
		m_body = http.m_body;  // 复制消息体
		m_complete = http.m_complete;  // 复制解析完成标志
		m_lastField = http.m_lastField;  // 复制最后一个头部字段
	}
	return *this;  // 返回当前对象引用
}

// 解析HTTP数据，返回解析的字节数
size_t CHttpParser::Parser(const Buffer& data)
{
	m_complete = false;  // 重置解析完成标志
	// 调用http_parser_execute进行解析，传入数据及长度
	size_t ret = http_parser_execute(
		&m_parser, &m_settings, data, data.size());
	if (m_complete == false) {  // 若解析未完成
		m_parser.http_errno = 0x7F;  // 设置错误码
		return 0;  // 返回0表示解析失败
	}
	return ret;  // 返回成功解析的字节数
}

// 静态回调函数，转发到成员函数OnMessageBegin
int CHttpParser::OnMessageBegin(http_parser* parser)
{
	return ((CHttpParser*)parser->data)->OnMessageBegin();  // 通过用户数据指针调用成员函数
}

// 静态回调函数，转发到成员函数OnUrl
int CHttpParser::OnUrl(http_parser* parser, const char* at, size_t length)
{
	return ((CHttpParser*)parser->data)->OnUrl(at, length);  // 通过用户数据指针调用成员函数
}

// 静态回调函数，转发到成员函数OnStatus
int CHttpParser::OnStatus(http_parser* parser, const char* at, size_t length)
{
	return ((CHttpParser*)parser->data)->OnStatus(at, length);  // 通过用户数据指针调用成员函数
}

// 静态回调函数，转发到成员函数OnHeaderField
int CHttpParser::OnHeaderField(http_parser* parser, const char* at, size_t length)
{
	return ((CHttpParser*)parser->data)->OnHeaderField(at, length);  // 通过用户数据指针调用成员函数
}

// 静态回调函数，转发到成员函数OnHeaderValue
int CHttpParser::OnHeaderValue(http_parser* parser, const char* at, size_t length)
{
	return ((CHttpParser*)parser->data)->OnHeaderValue(at, length);  // 通过用户数据指针调用成员函数
}

// 静态回调函数，转发到成员函数OnHeadersComplete
int CHttpParser::OnHeadersComplete(http_parser* parser)
{
	return ((CHttpParser*)parser->data)->OnHeadersComplete();  // 通过用户数据指针调用成员函数
}

// 静态回调函数，转发到成员函数OnBody
int CHttpParser::OnBody(http_parser* parser, const char* at, size_t length)
{
	return ((CHttpParser*)parser->data)->OnBody(at, length);  // 通过用户数据指针调用成员函数
}

// 静态回调函数，转发到成员函数OnMessageComplete
int CHttpParser::OnMessageComplete(http_parser* parser)
{
	return ((CHttpParser*)parser->data)->OnMessageComplete();  // 通过用户数据指针调用成员函数
}

// 消息开始时的处理函数，返回0表示成功
int CHttpParser::OnMessageBegin()
{
	return 0;  // 成功处理，返回0
}

// 处理解析到的URL数据，将其存入m_url成员
int CHttpParser::OnUrl(const char* at, size_t length)
{
	m_url = Buffer(at, length);  // 用解析到的URL数据初始化m_url
	return 0;  // 成功处理，返回0
}

// 处理解析到的状态数据，将其存入m_status成员
int CHttpParser::OnStatus(const char* at, size_t length)
{
	m_status = Buffer(at, length);  // 用解析到的状态数据初始化m_status
	return 0;  // 成功处理，返回0
}

// 处理解析到的头部字段，将其存入m_lastField成员
int CHttpParser::OnHeaderField(const char* at, size_t length)
{
	m_lastField = Buffer(at, length);  // 用解析到的头部字段初始化m_lastField
	return 0;  // 成功处理，返回0
}

// 处理解析到的头部值，将其与对应的头部字段存入m_HeaderValues映射
int CHttpParser::OnHeaderValue(const char* at, size_t length)
{
	m_HeaderValues[m_lastField] = Buffer(at, length);  // 将头部值与最后一个字段关联存储
	return 0;  // 成功处理，返回0
}

// 头部解析完成时的处理函数，返回0表示成功
int CHttpParser::OnHeadersComplete()
{
	return 0;  // 成功处理，返回0
}

// 处理解析到的消息体数据，将其存入m_body成员
int CHttpParser::OnBody(const char* at, size_t length)
{
	m_body = Buffer(at, length);  // 用解析到的消息体数据初始化m_body
	return 0;  // 成功处理，返回0
}

// 消息解析完成时的处理函数，设置m_complete为true
int CHttpParser::OnMessageComplete()
{
	m_complete = true;  // 标记消息解析完成
	return 0;  // 成功处理，返回0
}

// UrlParser类的构造函数，初始化URL
UrlParser::UrlParser(const Buffer& url)
{
	m_url = url;  // 初始化URL成员
}

// 解析URL，提取协议、主机、端口、URI及参数
int UrlParser::Parser()
{
	// 解析协议部分
	const char* pos = m_url;  // 指向URL起始位置
	const char* target = strstr(pos, "://");  // 查找协议分隔符"://"
	if (target == NULL)return -1;  // 未找到协议分隔符，返回错误
	m_protocol = Buffer(pos, target);  // 提取协议部分（如http、https）

	// 解析主机和端口部分
	pos = target + 3;  // 跳过"://"，指向主机开始位置
	target = strchr(pos, '/');  // 查找路径分隔符'/'
	if (target == NULL) {  // 若没有路径分隔符
		if (m_protocol.size() + 3 >= m_url.size())  // 检查URL长度是否合法
			return -2;  // URL格式错误，返回错误
		m_host = pos;  // 提取主机部分
		return 0;  // 解析成功
	}
	Buffer value = Buffer(pos, target);  // 提取主机和端口部分（不含路径）
	if (value.size() == 0)return -3;  // 主机部分为空，返回错误

	target = strchr(value, ':');  // 查找端口分隔符':'
	if (target != NULL) {  // 若存在端口
		m_host = Buffer(value, target);  // 提取主机部分
		m_port = atoi(Buffer(target + 1, (char*)value + value.size()));  // 提取端口并转换为整数
	}
	else {  // 若不存在端口
		m_host = value;  // 提取主机部分
	}

	// 解析URI部分
	pos = strchr(pos, '/');  // 重新定位到路径起始位置
	target = strchr(pos, '?');  // 查找参数分隔符'?'
	if (target == NULL) {  // 若没有参数
		m_uri = pos + 1;  // 提取URI部分（跳过'/'）
		return 0;  // 解析成功
	}
	else {  // 若存在参数
		m_uri = Buffer(pos + 1, target);  // 提取URI部分（到'?'为止）

		// 解析参数键值对
		pos = target + 1;  // 跳过'?'，指向参数开始位置
		const char* t = NULL;  // 临时指针，用于查找'='
		do {
			target = strchr(pos, '&');  // 查找参数分隔符'&'
			if (target == NULL) {  // 最后一个参数
				t = strchr(pos, '=');  // 查找键值分隔符'='
				if (t == NULL)return -4;  // 缺少'='，返回错误
				m_values[Buffer(pos, t)] = Buffer(t + 1);  // 存储键值对
			}
			else {  // 非最后一个参数
				Buffer kv(pos, target);  // 提取单个键值对字符串
				t = strchr(kv, '=');  // 查找键值分隔符'='
				if (t == NULL)return -5;  // 缺少'='，返回错误
				// 存储键值对（键为'='前部分，值为'='后到'&'前部分）
				m_values[Buffer(kv, t)] = Buffer(t + 1, (char*)kv + kv.size());
				pos = target + 1;  // 跳过'&'，处理下一个参数
			}
		} while (target != NULL);  // 直到所有参数处理完毕
	}

	return 0;  // 解析成功
}

// 通过参数名获取参数值
Buffer UrlParser::operator[](const Buffer& name) const
{
	auto it = m_values.find(name);  // 在参数映射中查找指定名称
	if (it == m_values.end())return Buffer();  // 未找到，返回空Buffer
	return it->second;  // 返回找到的参数值
}

// 设置URL并重置相关成员变量
void UrlParser::SetUrl(const Buffer& url)
{
	m_url = url;  // 设置新的URL
	m_protocol = "";  // 重置协议
	m_host = "";  // 重置主机
	m_port = 80;  // 重置端口为默认80
	m_values.clear();  // 清空参数映射
}