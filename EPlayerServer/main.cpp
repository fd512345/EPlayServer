#include "Process.h"  // 包含自定义的 Process.h 头文件，定义了 CProcess 类
#include "Logger.h"  // 包含自定义的 Logger.h 头文件，定义了日志相关功能

int CreateLogServer(CProcess* proc)  // 定义创建日志服务器的函数，参数为 CProcess 类型指针
{
	// 打印当前文件路径、行号、函数名以及进程 ID
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
	return 0;  // 函数执行成功，返回 0
}

int CreateClientServer(CProcess* proc)  // 定义创建客户端服务器的函数，参数为 CProcess 类型指针
{
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());  // 打印当前文件路径、行号、函数名以及进程 ID
	int fd = -1;  // 定义整型变量 fd 并初始化为 -1，用于存储文件描述符
	int ret = proc->RecvFD(fd);  // 调用 proc 对象的 RecvFD 方法接收文件描述符，返回值赋给 ret
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印当前文件路径、行号、函数名以及 RecvFD 方法的返回值 ret
	printf("%s(%d):<%s> fd=%d\n", __FILE__, __LINE__, __FUNCTION__, fd);  // 打印当前文件路径、行号、函数名以及接收到的文件描述符 fd
	sleep(1);  // 程序休眠 1 秒
	char buf[10] = "";  // 定义字符数组 buf，大小为 10，初始化为空字符串
	lseek(fd, 0, SEEK_SET);  // 将文件描述符 fd 的读写位置移动到文件开头
	read(fd, buf, sizeof(buf));  // 从文件描述符 fd 对应的文件中读取数据到 buf，读取长度为 buf 的大小
	printf("%s(%d):<%s> buf=%s\n", __FILE__, __LINE__, __FUNCTION__, buf);  // 打印当前文件路径、行号、函数名以及读取到的 buf 内容
	close(fd);  // 关闭文件描述符 fd
	return 0;  // 函数执行成功，返回 0
}
int main()
{
	CProcess::SwitchDeamon();  // 调用 CProcess 类的静态成员函数 SwitchDeamon
	CProcess procLog, procClients;  // 定义两个 CProcess 类型的对象，分别用于日志服务器和客户端服务器相关进程
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
	procLog.SetEntryFunction(CreateLogServer, &procLog);  // 为 procLog 对象设置入口函数为 CreateLogServer，传入自身指针
	int ret = procLog.CreateSubProcess();  // 调用 procLog 的 CreateSubProcess 方法创建子进程，返回值存入 ret
	if (ret != 0) {
		printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
		return -1;  // 如果创建子进程失败，返回 -1
	}
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
	procClients.SetEntryFunction(CreateClientServer, &procClients);  // 为 procClients 对象设置入口函数为 CreateClientServer，传入自身指针
	ret = procClients.CreateSubProcess();  // 调用 procClients 的 CreateSubProcess 方法创建子进程，返回值存入 ret
	if (ret != 0) {
		printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
		return -2;  // 如果创建子进程失败，返回 -2
	}
	printf("%s(%d):<%s> pid=%d\n", __FILE__, __LINE__, __FUNCTION__, getpid());
	usleep(10000);  // 主进程休眠 100 毫秒，确保子进程已启动
	int fd = open("./test.txt", O_RDWR | O_CREAT | O_APPEND);  // 以读写、创建、追加模式打开（或创建）test.txt文件，返回文件描述符fd
	printf("%s(%d):<%s> fd=%d\n", __FILE__, __LINE__, __FUNCTION__, fd);  // 打印当前文件、行号、函数名以及文件描述符fd的值
	if (fd == -1) return -3;  // 若文件打开失败（fd为-1），返回-3
	ret = procClients.SendFD(fd);  // 调用procclients对象的SendFD方法，发送文件描述符fd，返回值赋给ret
	printf("%s(%d):<%s> ret=%d\n", __FILE__, __LINE__, __FUNCTION__, ret);  // 打印当前文件、行号、函数名以及SendFD方法的返回值ret
	if (ret != 0)printf("errno:%d msg:%s\n", errno, strerror(errno));  // 若 ret 不等于 0，打印错误编号和对应的错误信息
	write(fd, "edoyun", 6);  // 向文件描述符fd对应的文件写入"edoyun"，共6个字节
	close(fd);  // 关闭文件描述符fd
	return 0;  // 函数正常结束，返回 0	return 0;  // 主函数正常返回 0
}