#include "EdoyunPlayerServer.h"  // 包含EdoyunPlayerServer类的头文件

int CreateLogServer(CProcess* proc)  // 创建日志服务器的函数，接收CProcess指针作为参数
{
	//printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 调试打印语句（注释）
	CLoggerServer server;  // 实例化日志服务器对象
	int ret = server.Start();  // 启动日志服务器，返回状态码
	if (ret != 0) {  // 若启动失败
		printf("%s(%d):<%s> pid=%d errno:%d msg:%s ret:%d\n",  // 打印错误信息，包含文件名、行号、函数名、进程ID、错误码、错误信息、返回值
			__FILE__, __LINE__, __FUNCTION__, getpid(), errno, strerror(errno), ret);
	}
	int fd = 0;  // 定义文件描述符变量
	while (true) {  // 无限循环接收文件描述符
		ret = proc->RecvFD(fd);  // 通过进程对象接收文件描述符，返回状态码
		printf("%s(%d):<%s> fd=%d\n", __FILE__, __LINE__, __FUNCTION__, fd);  // 打印接收的文件描述符
		if (fd <= 0)break;  // 若文件描述符无效，则退出循环
	}
	ret = server.Close();  // 关闭日志服务器，返回状态码
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印关闭操作的返回值
	return 0;  // 函数正常返回
}

int CreateClientServer(CProcess* proc)  // 创建客户端服务器的函数，接收CProcess指针作为参数
{
	//printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 调试打印语句（注释）
	int fd = -1;  // 定义文件描述符变量并初始化为-1
	int ret = proc->RecvFD(fd);  // 通过进程对象接收文件描述符，返回状态码
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印接收操作的返回值
	//printf("%s(%d):<%s> fd=%d\n", __FILE__, __LINE__, __FUNCTION__, fd);  // 调试打印语句（注释）
	sleep(1);  // 休眠1秒
	char buf[10] = "";  // 定义字符数组缓冲区
	lseek(fd, 0, SEEK_SET);  // 将文件指针移动到文件开头
	read(fd, buf, sizeof(buf));  // 从文件描述符读取数据到缓冲区
	//printf("%s(%d):<%s> buf=%s\n", __FILE__, __LINE__, __FUNCTION__, buf);  // 调试打印语句（注释）
	close(fd);  // 关闭文件描述符
	return 0;  // 函数正常返回
}

int LogTest()  // 日志测试函数
{
	char buffer[] = "hello edoyun! 冯老师";  // 定义测试字符串
	usleep(1000 * 100);  // 休眠0.1秒
	TRACEI("here is log %d %c %f %g %s 哈哈 嘻嘻 易道云", 10, 'A', 1.0f, 2.0, buffer);  // 打印INFO级日志
	DUMPD((void*)buffer, (size_t)sizeof(buffer));  // 打印缓冲区数据详情
	LOGE << 100 << " " << 'S' << " " << 0.12345f << " " << 1.23456789 << " " << buffer << " 易道云编程";  // 打印ERROR级日志
	return 0;  // 函数正常返回
}

int old_test()  // 旧的测试函数
{
	//CProcess::SwitchDeamon();  // 将进程切换为守护进程（注释）
	CProcess proclog, procclients;  // 实例化两个进程对象
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印当前进程ID
	proclog.SetEntryFunction(CreateLogServer, &proclog);  // 为日志进程设置入口函数及参数
	int ret = proclog.CreateSubProcess();  // 创建日志子进程，返回状态码
	if (ret != 0) {  // 若创建失败
		printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印错误信息
		return -1;  // 返回错误码
	}
	LogTest();  // 调用日志测试函数
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印当前进程ID
	CThread thread(LogTest);  // 实例化线程对象，绑定日志测试函数
	thread.Start();  // 启动线程
	procclients.SetEntryFunction(CreateClientServer, &procclients);  // 为客户端进程设置入口函数及参数
	ret = procclients.CreateSubProcess();  // 创建客户端子进程，返回状态码
	if (ret != 0) {  // 若创建失败
		printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印错误信息
		return -2;  // 返回错误码
	}
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印当前进程ID
	usleep(100 * 000);  // 休眠0.1秒（原写法可能为笔误，应为100000）
	int fd = open("./test.txt", O_RDWR | O_CREAT | O_APPEND);  // 打开或创建文件，获取文件描述符
	printf("%s(%d):<%s> fd=%d\n", __FILE__, __LINE__, __FUNCTION__, fd);  // 打印文件描述符
	if (fd == -1)return -3;  // 若文件打开失败，返回错误码
	ret = procclients.SendFD(fd);  // 向客户端进程发送文件描述符，返回状态码
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印发送操作的返回值
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若发送失败，打印错误信息
	write(fd, "edoyun", 6);  // 向文件写入数据
	close(fd);  // 关闭文件描述符
	CThreadPool pool;  // 实例化线程池对象
	ret = pool.Start(4);  // 启动线程池，设置线程数为4，返回状态码
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印启动操作的返回值
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若启动失败，打印错误信息
	ret = pool.AddTask(LogTest);  // 向线程池添加日志测试任务，返回状态码
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印添加任务的返回值
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若添加失败，打印错误信息
	ret = pool.AddTask(LogTest);  // 再次添加日志测试任务
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印返回值
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));
	ret = pool.AddTask(LogTest);  // 第三次添加日志测试任务
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));
	ret = pool.AddTask(LogTest);  // 第四次添加日志测试任务
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));
	(void)getchar();  // 等待用户输入，阻塞程序
	pool.Close();  // 关闭线程池
	proclog.SendFD(-1);  // 向日志进程发送无效文件描述符，触发退出
	(void)getchar();  // 再次等待用户输入
	return 0;  // 函数正常返回
}

int main()  // 主函数
{
	int ret = 0;  // 定义状态码变量
	CProcess proclog;  // 实例化日志进程对象
	ret = proclog.SetEntryFunction(CreateLogServer, &proclog);  // 为日志进程设置入口函数及参数
	ERR_RETURN(ret, -1);  // 若设置失败，返回错误码-1
	ret = proclog.CreateSubProcess();  // 创建日志子进程
	ERR_RETURN(ret, -2);  // 若创建失败，返回错误码-2
	CEdoyunPlayerServer business(2);  // 实例化业务对象，参数为2
	CServer server;  // 实例化服务器对象
	ret = server.Init(&business);  // 初始化服务器，绑定业务对象
	ERR_RETURN(ret, -3);  // 若初始化失败，返回错误码-3
	ret = server.Run();  // 运行服务器
	ERR_RETURN(ret, -4);  // 若运行失败，返回错误码-4
	return 0;  // 程序正常退出
}