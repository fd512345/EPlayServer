#include "Logger.h"  // 包含Logger类的头文件，声明了LogInfo和CLoggerServer等类

// LogInfo类构造函数，处理带格式化字符串的日志信息
LogInfo::LogInfo(
    const char* file, int line, const char* func,  // 文件名、行号、函数名
    pid_t pid, pthread_t tid, int level,          // 进程ID、线程ID、日志级别
    const char* fmt, ...                          // 格式化字符串及可变参数
)
{
    // 定义日志级别字符串数组，与级别索引对应
    const char sLevel[][8] = {
        "INFO","DEBUG","WARNING","ERROR","FATAL"
    };
    char* buf = NULL;  // 临时缓冲区，用于格式化字符串
    bAuto = false;     // 标记是否自动在析构时输出日志，此处为false
    // 格式化日志头部信息（文件名、行号、级别、时间、进程/线程ID、函数名）
    int count = asprintf(&buf, "%s(%d):[%s][%s]<%d-%d>(%s) ",
        file, line, sLevel[level],
        (char*)CLoggerServer::GetTimeStr(), pid, tid, func);
    if (count > 0) {  // 格式化成功
        m_buf = buf;  // 将格式化结果存入成员变量m_buf
        free(buf);    // 释放临时缓冲区
    }
    else return;      // 格式化失败则返回

    va_list ap;               // 定义可变参数列表
    va_start(ap, fmt);        // 初始化可变参数列表，从fmt后开始
    // 格式化可变参数部分
    count = vasprintf(&buf, fmt, ap);
    if (count > 0) {          // 格式化成功
        m_buf += buf;         // 追加到m_buf
        free(buf);            // 释放临时缓冲区
    }
    m_buf += "\n";            // 追加换行符
    va_end(ap);               // 结束可变参数处理
}

// LogInfo类构造函数，用于手动拼接日志内容（无初始格式化字符串）
LogInfo::LogInfo(const char* file, int line, const char* func, pid_t pid, pthread_t tid, int level)
{// 手动拼接日志内容，格式化日志头
    bAuto = true;  // 标记析构时自动输出日志
    // 定义日志级别字符串数组
    const char sLevel[][8] = {
        "INFO","DEBUG","WARNING","ERROR","FATAL"
    };
    char* buf = NULL;
    // 格式化日志头部信息
    int count = asprintf(&buf, "%s(%d):[%s][%s]<%d-%d>(%s) ",
        file, line, sLevel[level],
        (char*)CLoggerServer::GetTimeStr(), pid, tid, func);
    if (count > 0) {  // 格式化成功
        m_buf = buf;  // 存入m_buf
        free(buf);    // 释放缓冲区
    }
}

// LogInfo类构造函数，用于二进制数据的十六进制dump日志
LogInfo::LogInfo(
    const char* file, int line, const char* func,
    pid_t pid, pthread_t tid, int level,
    void* pData, size_t nSize  // 二进制数据指针及大小
)
{
    // 定义日志级别字符串数组
    const char sLevel[][8] = {
        "INFO","DEBUG","WARNING","ERROR","FATAL"
    };
    char* buf = NULL;
    bAuto = false;  // 不自动在析构时输出
    // 格式化日志头部信息
    int count = asprintf(&buf, "%s(%d):[%s][%s]<%d-%d>(%s)\n",
        file, line, sLevel[level],
        (char*)CLoggerServer::GetTimeStr(), pid, tid, func);
    if (count > 0) {
        m_buf = buf;
        free(buf);
    }
    else return;  // 格式化失败返回

    Buffer out;  // 临时缓冲区（未使用）
    size_t i = 0;
    char* Data = (char*)pData;  // 转换为字符指针便于访问字节
    for (; i < nSize; i++)  // 遍历二进制数据的每个字节
    {
        char buf[16] = "";
        // 将字节转换为两位十六进制字符串（带空格）
        snprintf(buf, sizeof(buf), "%02X ", Data[i] & 0xFF);
        m_buf += buf;  // 追加到日志缓冲区
        if (0 == ((i + 1) % 16)) {  // 每16个字节换行
            m_buf += "\t; ";  // 分隔十六进制与ASCII部分
            char buf[17] = "";
            // 复制16个字节到临时缓冲区
            memcpy(buf, Data + i - 15, 16);
            // 将不可见字符替换为'.'
            for (int j = 0; j < 16; j++)
                if ((buf[j] < 32) && (buf[j] >= 0))buf[j] = '.';
            m_buf += buf;  // 追加ASCII部分
            m_buf += "\n"; // 换行
        }
    }
    // 处理剩余不足16个字节的部分
    size_t k = i % 16;
    if (k != 0) {
        // 填充空格对齐
        for (size_t j = 0; j < 16 - k; j++) m_buf += "   ";
        m_buf += "\t; ";  // 分隔符
        // 处理剩余字节的ASCII显示
        for (size_t j = i - k; j <= i; j++) {
            // 可见字符直接显示，不可见字符用'.'代替
            if ((Data[i] & 0xFF) > 31 && ((Data[j] & 0xFF) < 0x7F)) {
                m_buf += Data[i];
            }
            else {
                m_buf += '.';
            }
        }
        m_buf += "\n";  // 换行
    }
}

// LogInfo类析构函数
LogInfo::~LogInfo()
{
    if (bAuto) {  // 如果标记为自动输出
        m_buf += "\n";  // 追加换行符
        CLoggerServer::Trace(*this);  // 调用日志服务器输出日志
    }
}