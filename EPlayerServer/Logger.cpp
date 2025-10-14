#include "Logger.h"  // 包含Logger相关头文件，提供日志功能所需的类和函数声明

// 带格式化字符串参数的LogInfo构造函数，用于创建包含格式化信息的日志对象
LogInfo::LogInfo(
    const char* file, int line, const char* func,
    pid_t pid, pthread_t tid, int level,
    const char* fmt, ...
)
{
    const char sLevel[][8] = { "INFO","DEBUG","WARNING","ERROR","FATAL" };  // 日志级别字符串数组，对应不同级别
    char* buf = NULL;  // 临时缓冲区，用于格式化字符串
    bAuto = false;  // 标记是否自动处理日志输出（此处为false，不自动）
    // 格式化日志头部信息（文件名、行号、日志级别、时间、进程ID、线程ID、函数名）
    int count = asprintf(&buf, "%s(%d):[%s][%s]<%d-%d>(%s) ",
        file, line, sLevel[level],
        (char*)CLoggerServer::GetTimeStr(), pid, tid, func);
    if (count > 0) {  // 若格式化成功
        m_buf = buf;  // 将格式化结果存入日志内容缓冲区
        free(buf);  // 释放临时缓冲区
    }
    else return;  // 格式化失败则返回

    va_list ap;  // 可变参数列表
    va_start(ap, fmt);  // 初始化可变参数列表
    // 格式化用户提供的日志内容
    count = vasprintf(&buf, fmt, ap);
    if (count > 0) {  // 若格式化成功
        m_buf += buf;  // 将内容追加到日志缓冲区
        free(buf);  // 释放临时缓冲区
    }
    m_buf += "\n";  // 追加换行符
    va_end(ap);  // 结束可变参数处理
}

// 无格式化字符串的LogInfo构造函数，用于创建需手动添加内容的日志对象
LogInfo::LogInfo(const char* file, int line, const char* func, pid_t pid, pthread_t tid, int level)
{// 手动拼接日志内容，格式化日志头
    bAuto = true;  // 标记为自动处理日志输出（析构时自动输出）
    const char sLevel[][8] = { "INFO","DEBUG","WARNING","ERROR","FATAL" };  // 日志级别字符串数组
    char* buf = NULL;  // 临时缓冲区
    // 格式化日志头部信息
    int count = asprintf(&buf, "%s(%d):[%s][%s]<%d-%d>(%s) ",
        file, line, sLevel[level],
        (char*)CLoggerServer::GetTimeStr(), pid, tid, func);
    if (count > 0) {  // 若格式化成功
        m_buf = buf;  // 存入日志缓冲区
        free(buf);  // 释放临时缓冲区
    }
}

// 带二进制数据的LogInfo构造函数，用于创建包含二进制数据十六进制及ASCII显示的日志对象
LogInfo::LogInfo(
    const char* file, int line, const char* func,
    pid_t pid, pthread_t tid, int level,
    void* pData, size_t nSize
)
{
    const char sLevel[][8] = { "INFO","DEBUG","WARNING","ERROR","FATAL" };  // 日志级别字符串数组
    char* buf = NULL;  // 临时缓冲区
    bAuto = false;  // 标记为不自动处理日志输出
    // 格式化日志头部信息
    int count = asprintf(&buf, "%s(%d):[%s][%s]<%d-%d>(%s)\n",
        file, line, sLevel[level],
        (char*)CLoggerServer::GetTimeStr(), pid, tid, func);
    if (count > 0) {  // 若格式化成功
        m_buf = buf;  // 存入日志缓冲区
        free(buf);  // 释放临时缓冲区
    }
    else return;  // 格式化失败则返回

    Buffer out;  // 未使用的缓冲区，可能为预留
    size_t i = 0;  // 循环计数器，用于遍历二进制数据
    char* Data = (char*)pData;  // 将二进制数据转为字符指针便于访问
    for (; i < nSize; i++)  // 遍历二进制数据的每个字节
    {
        char buf[16] = "";  // 临时存储单个字节的十六进制表示
        snprintf(buf, sizeof(buf), "%02X ", Data[i] & 0xFF);  // 转为两位十六进制字符串
        m_buf += buf;  // 追加到日志缓冲区
        if (0 == ((i + 1) % 16)) {  // 每16个字节为一行，添加ASCII表示
            m_buf += "\t; ";  // 分隔十六进制与ASCII部分
            char buf[17] = "";  // 存储16个字节的ASCII表示
            memcpy(buf, Data + i - 15, 16);  // 复制16个字节到缓冲区
            for (int j = 0; j < 16; j++)  // 将不可见字符替换为'.'
                if ((buf[j] < 32) && (buf[j] >= 0))buf[j] = '.';
            m_buf += buf;  // 追加ASCII部分到日志缓冲区

            m_buf += "\n";  // 换行
        }
    }
    // 处理最后一行不足16个字节的情况
    size_t k = i % 16;  // 计算最后一行的字节数
    if (k != 0) {  // 若不足16个字节
        for (size_t j = 0; j < 16 - k; j++) m_buf += "   ";  // 用空格补齐十六进制部分的长度
        m_buf += "\t; ";  // 分隔符
        for (size_t j = i - k; j < i; j++) {  // 遍历最后一行的字节
            if ((Data[j] & 0xFF) > 31 && ((Data[j] & 0xFF) < 0x7F)) {  // 若是可见字符
                m_buf += Data[j];  // 直接添加
            }
            else {  // 不可见字符
                m_buf += '.';  // 用'.'代替
            }
        }
        m_buf += "\n";  // 换行
    }
}

// LogInfo析构函数，若标记为自动处理则输出日志
LogInfo::~LogInfo()
{
    if (bAuto) {  // 若bAuto为true
        m_buf += "\n";  // 追加换行符
        CLoggerServer::Trace(*this);  // 调用日志服务器输出日志
    }
}