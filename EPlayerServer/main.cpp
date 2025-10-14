#include "EdoyunPlayerServer.h"  // 包含自定义的EdoyunPlayerServer头文件

// 功能：创建日志服务器，启动服务器并接收文件描述符
int CreateLogServer(CProcess* proc)
{
	//printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 调试打印（注释掉）
	CLoggerServer server;  // 定义日志服务器对象
	int ret = server.Start();  // 启动日志服务器
	if (ret != 0) {  // 若启动失败
		// 打印错误信息，包括文件名、行号、函数名、进程ID、错误码、错误信息和返回值
		printf("%s(%d):<%s> pid=%d errno:%d msg:%s ret:%d\n",
			__FILE__, __LINE__, __FUNCTION__, getpid(), errno, strerror(errno), ret);
	}
	int fd = 0;  // 文件描述符变量
	while (true) {  // 循环接收文件描述符
		ret = proc->RecvFD(fd);  // 接收文件描述符
		printf("%s(%d):<%s> fd=%d\n", __FILE__, __LINE__, __FUNCTION__, fd);  // 打印接收的文件描述符
		if (fd <= 0)break;  // 若文件描述符无效则退出循环
	}
	ret = server.Close();  // 关闭日志服务器
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印关闭结果
	return 0;  // 返回成功
}

// 功能：创建客户端服务器，接收文件描述符并读取内容
int CreateClientServer(CProcess* proc)
{
	//printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 调试打印（注释掉）
	int fd = -1;  // 文件描述符变量初始化
	int ret = proc->RecvFD(fd);  // 接收文件描述符
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印接收结果
	//printf("%s(%d):<%s> fd=%d\n", __FILE__, __LINE__, __FUNCTION__, fd);  // 调试打印（注释掉）
	sleep(1);  // 休眠1秒
	char buf[10] = "";  // 缓冲区初始化
	lseek(fd, 0, SEEK_SET);  // 将文件指针移到开头
	read(fd, buf, sizeof(buf));  // 从文件描述符读取数据到缓冲区
	//printf("%s(%d):<%s> buf=%s\n", __FILE__, __LINE__, __FUNCTION__, buf);  // 调试打印（注释掉）
	close(fd);  // 关闭文件描述符
	return 0;  // 返回成功
}

// 功能：日志测试函数，输出不同类型的日志信息
int LogTest()
{
	char buffer[] = "hello edoyun! 冯老师";  // 定义测试字符串
	usleep(1000 * 100);  // 休眠0.1秒
	// 输出INFO级别的跟踪日志，包含多种类型参数
	TRACEI("here is log %d %c %f %g %s 哈哈 嘻嘻 易道云", 10, 'A', 1.0f, 2.0, buffer);
	DUMPD((void*)buffer, (size_t)sizeof(buffer));  // 十六进制打印缓冲区数据
	// 输出ERROR级别的日志，包含多种类型参数
	LOGE << 100 << " " << 'S' << " " << 0.12345f << " " << 1.23456789 << " " << buffer << " 易道云编程";
	return 0;  // 返回成功
}

// 功能：旧的测试函数，创建子进程、线程、线程池等并进行相关测试
int old_test()
{
	//CProcess::SwitchDeamon();  // 切换为守护进程（注释掉）
	CProcess proclog, procclients;  // 定义两个进程对象
	// 打印当前进程ID等信息
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
	proclog.SetEntryFunction(CreateLogServer, &proclog);  // 设置日志进程的入口函数
	int ret = proclog.CreateSubProcess();  // 创建日志子进程
	if (ret != 0) {  // 若创建失败
		printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印错误信息
		return -1;  // 返回失败
	}
	LogTest();  // 执行日志测试
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印当前进程ID
	CThread thread(LogTest);  // 定义线程对象，绑定日志测试函数
	thread.Start();  // 启动线程
	procclients.SetEntryFunction(CreateClientServer, &procclients);  // 设置客户端进程的入口函数
	ret = procclients.CreateSubProcess();  // 创建客户端子进程
	if (ret != 0) {  // 若创建失败
		printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印错误信息
		return -2;  // 返回失败
	}
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印当前进程ID
	usleep(100 * 000);  // 休眠0.1秒（原写法可能笔误，应为100*1000）
	// 打开或创建test.txt文件，权限为读写、创建、追加
	int fd = open("./test.txt", O_RDWR | O_CREAT | O_APPEND);
	printf("%s(%d):<%s> fd=%d\n", __FILE__, __LINE__, __FUNCTION__, fd);  // 打印文件描述符
	if (fd == -1)return -3;  // 若打开失败返回-3
	ret = procclients.SendFD(fd);  // 向客户端进程发送文件描述符
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印发送结果
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若发送失败打印错误信息
	write(fd, "edoyun", 6);  // 向文件写入"edoyun"
	close(fd);  // 关闭文件描述符
	CThreadPool pool;  // 定义线程池对象
	ret = pool.Start(4);  // 启动线程池，设置4个线程
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印启动结果
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若启动失败打印错误信息
	ret = pool.AddTask(LogTest);  // 向线程池添加日志测试任务
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印添加结果
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若添加失败打印错误信息
	ret = pool.AddTask(LogTest);  // 再次添加日志测试任务
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印添加结果
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若添加失败打印错误信息
	ret = pool.AddTask(LogTest);  // 再次添加日志测试任务
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印添加结果
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若添加失败打印错误信息
	ret = pool.AddTask(LogTest);  // 再次添加日志测试任务
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印添加结果
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若添加失败打印错误信息
	(void)getchar();  // 等待用户输入
	pool.Close();  // 关闭线程池
	proclog.SendFD(-1);  // 向日志进程发送无效文件描述符（触发退出）
	(void)getchar();  // 等待用户输入
	return 0;  // 返回成功
}

// 功能：主函数，创建日志进程、业务服务器并运行
int Main()
{
	int ret = 0;  // 返回值变量
	CProcess proclog;  // 定义日志进程对象
	ret = proclog.SetEntryFunction(CreateLogServer, &proclog);  // 设置日志进程入口函数
	ERR_RETURN(ret, -1);  // 若失败返回-1（自定义宏）
	ret = proclog.CreateSubProcess();  // 创建日志子进程
	ERR_RETURN(ret, -2);  // 若失败返回-2（自定义宏）
	CEdoyunPlayerServer business(2);  // 定义业务服务器对象，参数为2
	CServer server;  // 定义服务器对象
	ret = server.Init(&business);  // 初始化服务器，关联业务逻辑
	ERR_RETURN(ret, -3);  // 若失败返回-3（自定义宏）
	ret = server.Run();  // 运行服务器
	ERR_RETURN(ret, -4);  // 若失败返回-4（自定义宏）
	return 0;  // 返回成功
}

#include "HttpParser.h"  // 包含HTTP解析器头文件

// 功能：HTTP解析测试函数，测试HTTP请求和URL解析
int http_test()
{
	// 定义一个HTTP GET请求字符串
	Buffer str = "GET /favicon.ico HTTP/1.1\r\n"
		"Host: 0.0.0.0=5000\r\n"
		"User-Agent: Mozilla/5.0 (X11; U; Linux i686; en-US; rv:1.9) Gecko/2008061015 Firefox/3.0\r\n"
		"Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*; q = 0.8\r\n"
		"Accept-Language: en-us,en;q=0.5\r\n"
		"Accept-Encoding: gzip,deflate\r\n"
		"Accept-Charset: ISO-8859-1,utf-8;q=0.7,*;q=0.7\r\n"
		"Keep-Alive: 300\r\n"
		"Connection: keep-alive\r\n"
		"\r\n";
	CHttpParser parser;  // 定义HTTP解析器对象
	size_t size = parser.Parser(str);  // 解析HTTP请求
	if (parser.Errno() != 0) {  // 若解析出错
		printf("errno %d\n", parser.Errno());  // 打印错误码
		return -1;  // 返回失败
	}
	if (size != 368) {  // 若解析长度不正确
		printf("size error:%lld  %lld\n", size, str.size());  // 打印长度错误信息
		return -2;  // 返回失败
	}
	// 打印解析得到的HTTP方法和URL
	printf("method %d url %s\n", parser.Method(), (char*)parser.Url());
	// 定义一个不完整的HTTP请求字符串
	str = "GET /favicon.ico HTTP/1.1\r\n"
		"Host: 0.0.0.0=5000\r\n"
		"User-Agent: Mozilla/5.0 (X11; U; Linux i686; en-US; rv:1.9) Gecko/2008061015 Firefox/3.0\r\n"
		"Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8\r\n";
	size = parser.Parser(str);  // 解析不完整的HTTP请求
	printf("errno %d size %lld\n", parser.Errno(), size);  // 打印错误码和解析长度
	if (parser.Errno() != 0x7F) {  // 若错误码不符合预期
		return -3;  // 返回失败
	}
	if (size != 0) {  // 若解析长度不符合预期
		return -4;  // 返回失败
	}
	// 定义一个URL字符串
	UrlParser url1("https://www.baidu.com/s?ie=utf8&oe=utf8&wd=httplib&tn=98010089_dg&ch=3");

	int ret = url1.Parser();  // 解析URL
	if (ret != 0) {  // 若解析失败
		printf("urlparser1 failed:%d\n", ret);  // 打印错误信息
		return -5;  // 返回失败
	}
	// 打印URL中解析出的查询参数
	printf("ie = %s except:utf8\n", (char*)url1["ie"]);
	printf("oe = %s except:utf8\n", (char*)url1["oe"]);
	printf("wd = %s except:httplib\n", (char*)url1["wd"]);
	printf("tn = %s except:98010089_dg\n", (char*)url1["tn"]);
	printf("ch = %s except:3\n", (char*)url1["ch"]);
	// 定义另一个URL字符串
	UrlParser url2("http://127.0.0.1:19811/?time=144000&salt=9527&user=test&sign=1234567890abcdef");
	ret = url2.Parser();  // 解析URL
	if (ret != 0) {  // 若解析失败
		printf("urlparser2 failed:%d\n", ret);  // 打印错误信息
		return -6;  // 返回失败
	}
	// 打印URL中解析出的查询参数、主机和端口
	printf("time = %s except:144000\n", (char*)url2["time"]);
	printf("salt = %s except:9527\n", (char*)url2["salt"]);
	printf("user = %s except:test\n", (char*)url2["user"]);
	printf("sign = %s except:1234567890abcdef\n", (char*)url2["sign"]);
	printf("host:%s port:%d\n", (char*)url2.Host(), url2.Port());
	return 0;  // 返回成功
}

#include "Sqlite3Client.h"  // 包含SQLite3客户端头文件

// 定义SQLite3的user_test表结构
DECLARE_TABLE_CLASS(user_test, _sqlite3_table_)
DECLARE_FIELD(TYPE_INT, user_id, NOT_NULL | PRIMARY_KEY | AUTOINCREMENT, "INTEGER", "", "", "")
DECLARE_FIELD(TYPE_VARCHAR, user_qq, NOT_NULL, "VARCHAR", "(15)", "", "")
DECLARE_FIELD(TYPE_VARCHAR, user_phone, NOT_NULL | DEFAULT, "VARCHAR", "(12)", "18888888888", "")
DECLARE_FIELD(TYPE_TEXT, user_name, 0, "TEXT", "", "", "")
DECLARE_TABLE_CLASS_EDN()

/* 注释掉的手动定义表结构的代码
class user_test :public _sqlite3_table_
{
public:
	virtual PTable Copy() const {
		return PTable(new user_test(*this));
	}
	user_test() :_sqlite3_table_() {
		Name = "user_test";
		{
			PField field(new _sqlite3_field_(TYPE_INT, "user_id", NOT_NULL | PRIMARY_KEY | AUTOINCREMENT, "INT", "", "", ""));
			FieldDefine.push_back(field);
			Fields["user_id"] = field;
		}
		{
			PField field(new _sqlite3_field_(TYPE_VARCHAR, "user_qq", NOT_NULL | PRIMARY_KEY | AUTOINCREMENT, "VARCHAR", "(15)", "", ""));
			FieldDefine.push_back(field);
			Fields["user_qq"] = field;
		}
	}
};*/

// 功能：SQLite3数据库测试函数，测试表的创建、插入、修改等操作
int sql_test()
{
	user_test test, value;  // 定义表对象和值对象
	printf("create:%s\n", (char*)test.Create());  // 打印创建表的SQL语句
	printf("Delete:%s\n", (char*)test.Delete(test));  // 打印删除记录的SQL语句
	value.Fields["user_qq"]->LoadFromStr("1817619619");  // 设置user_qq字段值
	value.Fields["user_qq"]->Condition = SQL_INSERT;  // 设置为插入条件
	printf("Insert:%s\n", (char*)test.Insert(value));  // 打印插入记录的SQL语句
	value.Fields["user_qq"]->LoadFromStr("123456789");  // 修改user_qq字段值
	value.Fields["user_qq"]->Condition = SQL_MODIFY;  // 设置为修改条件
	printf("Modify:%s\n", (char*)test.Modify(value));  // 打印修改记录的SQL语句
	printf("Query:%s\n", (char*)test.Query());  // 打印查询记录的SQL语句
	printf("Drop:%s\n", (char*)test.Drop());  // 打印删除表的SQL语句
	getchar();  // 等待用户输入
	int ret = 0;  // 返回值变量
	CDatabaseClient* pClient = new CSqlite3Client();  // 创建SQLite3客户端对象
	KeyValue args;  // 定义连接参数
	args["host"] = "test.db";  // 设置数据库文件路径
	ret = pClient->Connect(args);  // 连接数据库
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印连接结果
	ret = pClient->Exec(test.Create());  // 执行创建表操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	ret = pClient->Exec(test.Delete(value));  // 执行删除记录操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	value.Fields["user_qq"]->LoadFromStr("1817619619");  // 设置插入的user_qq值
	value.Fields["user_qq"]->Condition = SQL_INSERT;  // 设置为插入条件
	ret = pClient->Exec(test.Insert(value));  // 执行插入记录操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	value.Fields["user_qq"]->LoadFromStr("123456789");  // 设置修改的user_qq值
	value.Fields["user_qq"]->Condition = SQL_MODIFY;  // 设置为修改条件
	ret = pClient->Exec(test.Modify(value));  // 执行修改记录操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	Result result;  // 定义结果集对象
	ret = pClient->Exec(test.Query(), result, test);  // 执行查询操作并获取结果
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	ret = pClient->Exec(test.Drop());  // 执行删除表操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	ret = pClient->Close();  // 关闭数据库连接
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印关闭结果
	//getchar();  // 等待用户输入（注释掉）
	return 0;  // 返回成功
}

#include "MysqlClient.h"  // 包含MySQL客户端头文件

// 定义MySQL的user_test_mysql表结构
DECLARE_TABLE_CLASS(user_test_mysql, _mysql_table_)
DECLARE_MYSQL_FIELD(TYPE_INT, user_id, NOT_NULL | PRIMARY_KEY | AUTOINCREMENT, "INTEGER", "", "", "")
DECLARE_MYSQL_FIELD(TYPE_VARCHAR, user_qq, NOT_NULL, "VARCHAR", "(15)", "", "")
DECLARE_MYSQL_FIELD(TYPE_VARCHAR, user_phone, NOT_NULL | DEFAULT, "VARCHAR", "(12)", "18888888888", "")
DECLARE_MYSQL_FIELD(TYPE_TEXT, user_name, 0, "TEXT", "", "", "")
DECLARE_TABLE_CLASS_EDN()

// 功能：MySQL数据库测试函数，测试表的创建、插入、修改等操作
int mysql_test()
{
	user_test_mysql test, value;  // 定义表对象和值对象
	printf("create:%s\n", (char*)test.Create());  // 打印创建表的SQL语句
	printf("Delete:%s\n", (char*)test.Delete(test));  // 打印删除记录的SQL语句
	value.Fields["user_qq"]->LoadFromStr("1817619619");  // 设置user_qq字段值
	value.Fields["user_qq"]->Condition = SQL_INSERT;  // 设置为插入条件
	printf("Insert:%s\n", (char*)test.Insert(value));  // 打印插入记录的SQL语句
	value.Fields["user_qq"]->LoadFromStr("123456789");  // 修改user_qq字段值
	value.Fields["user_qq"]->Condition = SQL_MODIFY;  // 设置为修改条件
	printf("Modify:%s\n", (char*)test.Modify(value));  // 打印修改记录的SQL语句
	printf("Query:%s\n", (char*)test.Query());  // 打印查询记录的SQL语句
	printf("Drop:%s\n", (char*)test.Drop());  // 打印删除表的SQL语句
	getchar();  // 等待用户输入
	int ret = 0;  // 返回值变量
	CDatabaseClient* pClient = new CMysqlClient();  // 创建MySQL客户端对象
	KeyValue args;  // 定义连接参数
	args["host"] = "192.168.1.100";  // 设置主机地址
	args["user"] = "root";  // 设置用户名
	args["password"] = "123456";  // 设置密码
	args["port"] = 3306;  // 设置端口
	args["db"] = "edoyun";  // 设置数据库名
	ret = pClient->Connect(args);  // 连接数据库
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印连接结果
	ret = pClient->Exec(test.Create());  // 执行创建表操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	ret = pClient->Exec(test.Delete(value));  // 执行删除记录操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	value.Fields["user_qq"]->LoadFromStr("1817619619");  // 设置插入的user_qq值
	value.Fields["user_qq"]->Condition = SQL_INSERT;  // 设置为插入条件
	ret = pClient->Exec(test.Insert(value));  // 执行插入记录操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	value.Fields["user_qq"]->LoadFromStr("123456789");  // 设置修改的user_qq值
	value.Fields["user_qq"]->Condition = SQL_MODIFY;  // 设置为修改条件
	ret = pClient->Exec(test.Modify(value));  // 执行修改记录操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	Result result;  // 定义结果集对象
	ret = pClient->Exec(test.Query(), result, test);  // 执行查询操作并获取结果
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	ret = pClient->Exec(test.Drop());  // 执行删除表操作
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印执行结果
	ret = pClient->Close();  // 关闭数据库连接
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印关闭结果
	//getchar();  // 等待用户输入（注释掉）
	return 0;  // 返回成功
}

#include "Crypto.h"  // 包含加密相关头文件

// 功能：加密测试函数，测试MD5加密功能
int crypto_test()
{
	Buffer data = "abcdef";  // 定义待加密数据
	data = Crypto::MD5(data);  // 进行MD5加密
	// 打印预期结果和实际加密结果
	printf("except E80B5017098950FC58AAD83C8C14978E %s\n", (char*)data);
	return 0;  // 返回成功
}

// 功能：程序入口函数，调用各测试函数或主函数
int main()
{
	int ret = 0;  // 返回值变量
	//int ret = http_test();  // 调用HTTP测试函数（注释掉）
	//ret = sql_test();  // 调用SQLite3测试函数（注释掉）
	//ret = mysql_test();  // 调用MySQL测试函数（注释掉）
	//ret = crypto_test();  // 调用加密测试函数（注释掉）
	ret = Main();  // 调用主函数
	printf("main:ret = %d\n", ret);  // 打印主函数返回结果
	return ret;  // 返回结果
}