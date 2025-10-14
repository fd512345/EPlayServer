#pragma once  // 防止头文件被重复包含
#include "Logger.h"  // 包含日志相关类定义
#include "CServer.h"  // 包含服务器基类CServer定义
#include "HttpParser.h"  // 包含HTTP解析器类定义
#include "Crypto.h"  // 包含加密工具类Crypto定义
#include "MysqlClient.h"  // 包含MySQL客户端类定义
#include "jsoncpp/json.h"  // 包含JSON处理库头文件
#include <map>  // 包含map容器头文件

// 声明edoyunLogin_user_mysql表类，继承自_mysql_table_
DECLARE_TABLE_CLASS(edoyunLogin_user_mysql, _mysql_table_)
// 声明user_id字段：整数类型，非空、主键、自增，数据库类型为INTEGER
DECLARE_MYSQL_FIELD(TYPE_INT, user_id, NOT_NULL | PRIMARY_KEY | AUTOINCREMENT, "INTEGER", "", "", "")
// 声明user_qq字段：字符串类型，非空，数据库类型为VARCHAR(15)，存储QQ号
DECLARE_MYSQL_FIELD(TYPE_VARCHAR, user_qq, NOT_NULL, "VARCHAR", "(15)", "", "")  //QQ号
// 声明user_phone字段：字符串类型，默认值为'18888888888'，数据库类型为VARCHAR(11)，存储手机号
DECLARE_MYSQL_FIELD(TYPE_VARCHAR, user_phone, DEFAULT, "VARCHAR", "(11)", "'18888888888'", "")  //手机
// 声明user_name字段：文本类型，非空，数据库类型为TEXT，存储姓名
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_name, NOT_NULL, "TEXT", "", "", "")    //姓名
// 声明user_nick字段：文本类型，非空，数据库类型为TEXT，存储昵称
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_nick, NOT_NULL, "TEXT", "", "", "")    //昵称
// 声明user_wechat字段：文本类型，默认值为NULL，数据库类型为TEXT，存储微信
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_wechat, DEFAULT, "TEXT", "", "NULL", "")
// 声明user_wechat_id字段：文本类型，默认值为NULL，数据库类型为TEXT，存储微信号
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_wechat_id, DEFAULT, "TEXT", "", "NULL", "")
// 声明user_address字段：文本类型，默认值为空，数据库类型为TEXT，存储地址
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_address, DEFAULT, "TEXT", "", "", "")
// 声明user_province字段：文本类型，默认值为空，数据库类型为TEXT，存储省份
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_province, DEFAULT, "TEXT", "", "", "")
// 声明user_country字段：文本类型，默认值为空，数据库类型为TEXT，存储国家/地区
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_country, DEFAULT, "TEXT", "", "", "")
// 声明user_age字段：整数类型，默认值18且带检查约束，数据库类型为INTEGER，存储年龄
DECLARE_MYSQL_FIELD(TYPE_INT, user_age, DEFAULT | CHECK, "INTEGER", "", "18", "")
// 声明user_male字段：整数类型，默认值1，数据库类型为BOOL，存储性别（1为男）
DECLARE_MYSQL_FIELD(TYPE_INT, user_male, DEFAULT, "BOOL", "", "1", "")
// 声明user_flags字段：文本类型，默认值0，数据库类型为TEXT，存储标志位
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_flags, DEFAULT, "TEXT", "", "0", "")
// 声明user_experience字段：实数类型，默认值0.0，数据库类型为REAL，存储经验值
DECLARE_MYSQL_FIELD(TYPE_REAL, user_experience, DEFAULT, "REAL", "", "0.0", "")
// 声明user_level字段：整数类型，默认值0且带检查约束，数据库类型为INTEGER，存储等级
DECLARE_MYSQL_FIELD(TYPE_INT, user_level, DEFAULT | CHECK, "INTEGER", "", "0", "")
// 声明user_class_priority字段：文本类型，默认值为空，数据库类型为TEXT，存储等级优先级
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_class_priority, DEFAULT, "TEXT", "", "", "")
// 声明user_time_per_viewer字段：实数类型，默认值为空，数据库类型为REAL，存储人均观看时间
DECLARE_MYSQL_FIELD(TYPE_REAL, user_time_per_viewer, DEFAULT, "REAL", "", "", "")
// 声明user_career字段：文本类型，无属性，数据库类型为TEXT，存储职业
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_career, NONE, "TEXT", "", "", "")
// 声明user_password字段：文本类型，非空，数据库类型为TEXT，存储密码
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_password, NOT_NULL, "TEXT", "", "", "")
// 声明user_birthday字段：整数类型，无属性，数据库类型为DATETIME，存储生日
DECLARE_MYSQL_FIELD(TYPE_INT, user_birthday, NONE, "DATETIME", "", "", "")
// 声明user_describe字段：文本类型，无属性，数据库类型为TEXT，存储描述
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_describe, NONE, "TEXT", "", "", "")
// 声明user_education字段：文本类型，无属性，数据库类型为TEXT，存储学历
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_education, NONE, "TEXT", "", "", "")
// 声明user_register_time字段：整数类型，默认值为当前时间，数据库类型为DATETIME，存储注册时间
DECLARE_MYSQL_FIELD(TYPE_INT, user_register_time, DEFAULT, "DATETIME", "", "LOCALTIME()", "")
DECLARE_TABLE_CLASS_EDN()  // 结束表类声明

/*
* 1. 客户端的地址问题
* 2. 连接回调的参数问题
* 3. 接收回调的参数问题
*/
// 宏定义：若ret非0则输出错误日志并返回错误码
#define ERR_RETURN(ret, err) if(ret!=0){TRACEE("ret= %d errno = %d msg = [%s]", ret, errno, strerror(errno));return err;}

// 宏定义：若ret非0则输出警告日志并继续循环
#define WARN_CONTINUE(ret) if(ret!=0){TRACEW("ret= %d errno = %d msg = [%s]", ret, errno, strerror(errno));continue;}

// 易播播放器服务器类，继承自业务基类CBusiness
class CEdoyunPlayerServer :
	public CBusiness
{
public:
	// 构造函数：初始化线程池数量
	CEdoyunPlayerServer(unsigned count) :CBusiness() {
		m_count = count;  // 保存线程池数量
	}
	// 析构函数：释放资源（数据库连接、epoll、线程池、客户端连接）
	~CEdoyunPlayerServer() {
		if (m_db) {  // 若数据库连接存在
			CDatabaseClient* db = m_db;  // 临时保存数据库指针
			m_db = NULL;  // 清空成员变量
			db->Close();  // 关闭数据库连接
			delete db;  // 释放数据库对象
		}
		m_epoll.Close();  // 关闭epoll
		m_pool.Close();  // 关闭线程池
		for (auto it : m_mapClients) {  // 遍历客户端映射表
			if (it.second) {  // 若客户端对象存在
				delete it.second;  // 释放客户端对象
			}
		}
		m_mapClients.clear();  // 清空客户端映射表
	}

	// 功能：业务处理入口，初始化数据库、设置回调、创建epoll和线程池、处理客户端连接
	virtual int BusinessProcess(CProcess* proc) {
		using namespace std::placeholders;  // 引入占位符命名空间
		int ret = 0;  // 保存函数返回值

		m_db = new CMysqlClient();  // 创建MySQL客户端对象
		if (m_db == NULL) {  // 若内存分配失败
			TRACEE("no more memory!");  // 输出错误日志
			return -1;  // 返回错误码
		}

		KeyValue args;  // 数据库连接参数键值对
		args["host"] = "192.168.1.100";  // 数据库主机地址
		args["user"] = "root";  // 数据库用户名
		args["password"] = "123456";  // 数据库密码
		args["port"] = 3306;  // 数据库端口
		args["db"] = "edoyun";  // 数据库名称
		ret = m_db->Connect(args);  // 连接数据库
		ERR_RETURN(ret, -2);  // 若连接失败则返回错误

		edoyunLogin_user_mysql user;  // 创建用户表对象
		ret = m_db->Exec(user.Create());  // 执行创建表SQL
		ERR_RETURN(ret, -3);  // 若执行失败则返回错误

		// 设置连接回调函数（绑定当前对象的Connected方法）
		ret = setConnectedCallback(&CEdoyunPlayerServer::Connected, this, _1);
		ERR_RETURN(ret, -4);  // 若设置失败则返回错误

		// 设置接收数据回调函数（绑定当前对象的Received方法）
		ret = setRecvCallback(&CEdoyunPlayerServer::Received, this, _1, _2);
		ERR_RETURN(ret, -5);  // 若设置失败则返回错误

		ret = m_epoll.Create(m_count);  // 创建epoll实例
		ERR_RETURN(ret, -6);  // 若创建失败则返回错误

		ret = m_pool.Start(m_count);  // 启动线程池（指定线程数量）
		ERR_RETURN(ret, -7);  // 若启动失败则返回错误

		for (unsigned i = 0; i < m_count; i++) {  // 向线程池添加任务
			ret = m_pool.AddTask(&CEdoyunPlayerServer::ThreadFunc, this);  // 添加线程处理函数
			ERR_RETURN(ret, -8);  // 若添加失败则返回错误
		}

		int sock = 0;  // 客户端socket描述符
		sockaddr_in addrin;  // 客户端地址结构
		while (m_epoll != -1) {  // 循环接收客户端连接
			ret = proc->RecvSocket(sock, &addrin);  // 接收新的客户端socket
			TRACEI("RecvSocket ret=%d", ret);  // 输出接收结果日志
			if (ret < 0 || (sock == 0))break;  // 若接收失败或socket无效则退出循环

			CSocketBase* pClient = new CSocket(sock);  // 创建客户端socket对象
			if (pClient == NULL)continue;  // 若内存分配失败则继续下一次循环

			// 初始化客户端socket（指定地址和IP类型）
			ret = pClient->Init(CSockParam(&addrin, SOCK_ISIP));
			WARN_CONTINUE(ret);  // 若初始化失败则输出警告并继续

			// 将客户端socket添加到epoll（监听事件）
			ret = m_epoll.Add(sock, EpollData((void*)pClient));
			if (m_connectedcallback) {  // 若连接回调存在
				(*m_connectedcallback)(pClient);  // 调用连接回调
			}
			WARN_CONTINUE(ret);  // 若添加失败则输出警告并继续
		}
		return 0;  // 正常退出返回0
	}

private:
	// 功能：客户端连接处理回调，打印客户端地址和端口信息
	int Connected(CSocketBase* pClient) {
		//TODO:客户端连接处理 简单打印一下客户端信息
		sockaddr_in* paddr = *pClient;  // 获取客户端地址结构
		// 输出客户端连接信息（IP和端口）
		TRACEI("client connected addr %s port:%d", inet_ntoa(paddr->sin_addr), paddr->sin_port);
		return 0;  // 处理成功返回0
	}

	// 功能：接收数据处理回调，解析HTTP请求并返回响应
	int Received(CSocketBase* pClient, const Buffer& data) {
		TRACEI("接收到数据！");  // 输出接收数据日志
		//TODO:主要业务，在此处理
		//HTTP 解析
		int ret = 0;  // 保存处理结果
		Buffer response = "";  // 保存响应数据
		ret = HttpParser(data);  // 解析HTTP请求
		TRACEI("HttpParser ret=%d", ret);  // 输出解析结果

		//验证结果的反馈
		if (ret != 0) {//验证失败
			TRACEE("http parser failed!%d", ret);  // 输出解析失败日志
		}
		response = MakeResponse(ret);  // 生成响应数据
		ret = pClient->Send(response);  // 发送响应给客户端
		if (ret != 0) {  // 若发送失败
			TRACEE("http response failed!%d [%s]", ret, (char*)response);  // 输出发送失败日志
		}
		else {  // 若发送成功
			TRACEI("http response success!%d", ret);  // 输出发送成功日志
		}
		return 0;  // 处理成功返回0
	}

	// 功能：解析HTTP请求数据，处理GET登录请求并验证签名
	int HttpParser(const Buffer& data) {
		CHttpParser parser;  // 创建HTTP解析器对象
		size_t size = parser.Parser(data);  // 解析HTTP数据
		// 若解析长度为0或解析出错
		if (size == 0 || (parser.Errno() != 0)) {
			TRACEE("size %llu errno:%u", size, parser.Errno());  // 输出错误日志
			return -1;  // 返回错误码
		}

		if (parser.Method() == HTTP_GET) {  // 若为GET请求
			//get 处理
			// 构建完整URL（拼接服务器地址和请求路径）
			UrlParser url("https://192.168.1.100" + parser.Url());
			int ret = url.Parser();  // 解析URL
			if (ret != 0) {  // 若解析失败
				TRACEE("ret = %d url[%s]", ret, "https://192.168.1.100" + parser.Url());  // 输出错误日志
				return -2;  // 返回错误码
			}

			Buffer uri = url.Uri();  // 获取URI路径
			TRACEI("**** uri = %s", (char*)uri);  // 输出URI日志
			if (uri == "login") {  // 若为登录请求
				//处理登录
				Buffer time = url["time"];  // 获取时间参数
				Buffer salt = url["salt"];  // 获取盐值参数
				Buffer user = url["user"];  // 获取用户名参数
				Buffer sign = url["sign"];  // 获取签名参数
				// 输出登录参数日志
				TRACEI("time %s salt %s user %s sign %s", (char*)time, (char*)salt, (char*)user, (char*)sign);

				//数据库的查询
				edoyunLogin_user_mysql dbuser;  // 创建用户表对象
				Result result;  // 保存查询结果
				// 生成查询SQL（根据用户名查询）
				Buffer sql = dbuser.Query("user_name=\"" + user + "\"");
				ret = m_db->Exec(sql, result, dbuser);  // 执行查询
				if (ret != 0) {  // 若查询失败
					TRACEE("sql=%s ret=%d", (char*)sql, ret);  // 输出错误日志
					return -3;  // 返回错误码
				}
				if (result.size() == 0) {  // 若查询结果为空（用户不存在）
					TRACEE("no result sql=%s ret=%d", (char*)sql, ret);  // 输出错误日志
					return -4;  // 返回错误码
				}
				if (result.size() != 1) {  // 若查询结果不止一条（数据异常）
					TRACEE("more than one sql=%s ret=%d", (char*)sql, ret);  // 输出错误日志
					return -5;  // 返回错误码
				}

				auto user1 = result.front();  // 获取第一条查询结果
				// 获取用户密码（从查询结果中）
				Buffer pwd = *user1->Fields["user_password"]->Value.String;
				TRACEI("password = %s", (char*)pwd);  // 输出密码日志

				//登录请求的验证
				const char* MD5_KEY = "*&^%$#@b.v+h-b*g/h@n!h#n$d^ssx,.kl<kl";  // MD5密钥
				// 拼接待加密字符串（时间+密钥+密码+盐值）
				Buffer md5str = time + MD5_KEY + pwd + salt;
				Buffer md5 = Crypto::MD5(md5str);  // 计算MD5哈希
				TRACEI("md5 = %s", (char*)md5);  // 输出MD5结果

				if (md5 == sign) {  // 若计算的MD5与签名一致
					return 0;  // 验证成功返回0
				}
				return -6;  // 签名验证失败返回错误码
			}
		}
		else if (parser.Method() == HTTP_POST) {  // 若为POST请求
			//post 处理（预留）
		}
		return -7;  // 其他请求类型返回错误码
	}

	// 功能：根据处理结果生成HTTP响应数据
	Buffer MakeResponse(int ret) {
		Json::Value root;  // JSON根对象
		root["status"] = ret;  // 设置状态码
		if (ret != 0) {  // 若处理失败
			root["message"] = "登录失败，可能是用户名或者密码错误！";  // 设置错误消息
		}
		else {  // 若处理成功
			root["message"] = "success";  // 设置成功消息
		}

		Buffer json = root.toStyledString();  // 将JSON对象转换为字符串
		Buffer result = "HTTP/1.1 200 OK\r\n";  // HTTP响应行

		time_t t;  // 时间变量
		time(&t);  // 获取当前时间
		tm* ptm = localtime(&t);  // 转换为本地时间
		char temp[64] = "";  // 临时缓冲区
		// 格式化时间字符串（GMT格式）
		strftime(temp, sizeof(temp), "%a, %d %b %G %T GMT\r\n", ptm);
		Buffer Date = Buffer("Date: ") + temp;  // 构建Date响应头

		// 构建Server响应头
		Buffer Server = "Server: Edoyun/1.0\r\nContent-Type: text/html; charset=utf-8\r\nX-Frame-Options: DENY\r\n";
		// 构建Content-Length响应头（设置响应体长度）
		snprintf(temp, sizeof(temp), "%d", json.size());
		Buffer Length = Buffer("Content-Length: ") + temp + "\r\n";
		// 构建其他安全相关响应头
		Buffer Stub = "X-Content-Type-Options: nosniff\r\nReferrer-Policy: same-origin\r\n\r\n";

		// 拼接完整响应（响应行+响应头+空行+响应体）
		result += Date + Server + Length + Stub + json;
		TRACEI("response: %s", (char*)result);  // 输出响应日志
		return result;  // 返回响应数据
	}

private:
	// 功能：线程处理函数，循环等待epoll事件并处理客户端数据
	int ThreadFunc() {
		int ret = 0;  // 保存处理结果
		EPEvents events;  // 保存epoll事件
		while (m_epoll != -1) {  // 循环处理（epoll有效）
			ssize_t size = m_epoll.WaitEvents(events);  // 等待epoll事件
			if (size < 0)break;  // 若等待失败则退出循环

			if (size > 0) {  // 若有事件发生
				for (ssize_t i = 0; i < size; i++)  // 遍历所有事件
				{
					if (events[i].events & EPOLLERR) {  // 若为错误事件
						break;  // 退出循环
					}
					else if (events[i].events & EPOLLIN) {  // 若为可读事件
						// 从事件数据中获取客户端对象
						CSocketBase* pClient = (CSocketBase*)events[i].data.ptr;
						if (pClient) {  // 若客户端对象有效
							Buffer data;  // 保存接收的数据
							ret = pClient->Recv(data);  // 接收客户端数据
							TRACEI("recv data size %d", ret);  // 输出接收数据大小

							if (ret <= 0) {  // 若接收失败或连接关闭
								TRACEW("ret= %d errno = %d msg = [%s]", ret, errno, strerror(errno));  // 输出警告日志
								m_epoll.Del(*pClient);  // 从epoll中移除客户端
								continue;  // 继续下一个事件
							}

							if (m_recvcallback) {  // 若接收回调存在
								(*m_recvcallback)(pClient, data);  // 调用接收回调处理数据
							}
						}
					}
				}
			}
		}
		return 0;  // 线程退出返回0
	}

private:
	CEpoll m_epoll;  // epoll实例，用于I/O多路复用
	std::map<int, CSocketBase*> m_mapClients;  // 客户端socket映射表（fd到对象）
	CThreadPool m_pool;  // 线程池，用于处理客户端请求
	unsigned m_count;  // 线程数量
	CDatabaseClient* m_db;  // 数据库客户端对象，用于数据库操作
};