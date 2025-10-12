#pragma once  // 防止头文件重复包含
#include <unistd.h>  // 包含UNIX标准函数定义（如usleep、close等）
#include <pthread.h>  // 包含POSIX线程库相关定义
#include <fcntl.h>  // 包含文件控制相关函数（如fcntl）
#include <signal.h>  // 包含信号处理相关函数
#include <map>  // 包含STL map容器
#include "Function.h"  // 包含函数对象基类定义


class CThread  // 线程类，封装POSIX线程操作
{
public:
    CThread() {  // 默认构造函数
        m_function = NULL;  // 初始化函数对象指针为NULL
        m_thread = 0;  // 初始化线程ID为0（无效值）
        m_bpaused = false;  // 初始化暂停标志为false（不暂停）
    }

    // 带函数参数的构造函数，绑定线程执行函数
    template<typename _FUNCTION_, typename... _ARGS_>
    CThread(_FUNCTION_ func, _ARGS_... args)
        :m_function(new CFunction<_FUNCTION_, _ARGS_...>(func, args...))  // 创建函数对象并绑定
    {
        m_thread = 0;  // 初始化线程ID为0
        m_bpaused = false;  // 初始化暂停标志为false
    }

    ~CThread() {}  // 析构函数（空实现，资源释放由Stop等方法处理）
public:
    CThread(const CThread&) = delete;  // 禁用拷贝构造函数
    CThread operator=(const CThread&) = delete;  // 禁用赋值运算符
public:
    // 设置线程执行函数（模板方法，支持可变参数）
    template<typename _FUNCTION_, typename... _ARGS_>
    int SetThreadFunc(_FUNCTION_ func, _ARGS_... args)
    {
        m_function = new CFunction<_FUNCTION_, _ARGS_...>(func, args...);  // 创建函数对象
        if (m_function == NULL)return -1;  // 内存分配失败返回错误
        return 0;  // 成功返回0
    }

    // 启动线程
    int Start() {
        pthread_attr_t attr;  // 线程属性结构体
        int ret = 0;

        ret = pthread_attr_init(&attr);  // 初始化线程属性
        if (ret != 0)return -1;  // 初始化失败返回错误

        // 设置线程为可连接状态（可通过pthread_join回收）
        ret = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);
        if (ret != 0)return -2;  // 设置失败返回错误

        // 创建线程，执行ThreadEntry静态方法
        ret = pthread_create(&m_thread, &attr, &CThread::ThreadEntry, this);
        if (ret != 0)return -4;  // 创建失败返回错误

        // 将线程ID与当前对象关联，存入静态map
        m_mapThread[m_thread] = this;

        ret = pthread_attr_destroy(&attr);  // 销毁线程属性（释放资源）
        if (ret != 0)return -5;  // 销毁失败返回错误

        return 0;  // 成功返回0
    }

    // 暂停/恢复线程（通过SIGUSR1信号控制）
    int Pause() {
        if (m_thread != 0)return -1;  // 线程未启动则返回错误（此处逻辑可能有误，应为m_thread==0时返回错误？）

        if (m_bpaused) {  // 若已暂停，则恢复运行
            m_bpaused = false;
            return 0;
        }

        // 若未暂停，则设置暂停标志并发送SIGUSR1信号
        m_bpaused = true;
        int ret = pthread_kill(m_thread, SIGUSR1);
        if (ret != 0) {  // 信号发送失败，恢复标志
            m_bpaused = false;
            return -2;
        }
        return 0;
    }

    // 停止线程
    int Stop() {
        if (m_thread != 0) {  // 线程已启动
            pthread_t thread = m_thread;  // 保存当前线程ID
            m_thread = 0;  // 标记线程为无效

            // 设置超时时间（100ms）
            timespec ts;
            ts.tv_sec = 0;
            ts.tv_nsec = 100 * 1000000;

            // 尝试超时连接线程（回收资源）
            int ret = pthread_timedjoin_np(thread, NULL, &ts);
            if (ret == ETIMEDOUT) {  // 超时未结束，强制分离并发送终止信号
                pthread_detach(thread);  // 分离线程（自动回收资源）
                pthread_kill(thread, SIGUSR2);  // 发送SIGUSR2信号终止线程
            }
        }
        return 0;
    }

    // 判断线程是否有效（是否已启动且未停止）
    bool isValid()const { return m_thread != 0; }

private:
    // 线程入口函数（静态方法，适配pthread_create接口）
    static void* ThreadEntry(void* arg) {
        CThread* thiz = (CThread*)arg;  // 将参数转换为CThread对象指针

        // 初始化信号处理
        struct sigaction act = { 0 };
        sigemptyset(&act.sa_mask);  // 清空信号掩码
        act.sa_flags = SA_SIGINFO;  // 使用sa_sigaction回调
        act.sa_sigaction = &CThread::Sigaction;  // 设置信号处理函数
        sigaction(SIGUSR1, &act, NULL);  // 注册SIGUSR1信号处理
        sigaction(SIGUSR2, &act, NULL);  // 注册SIGUSR2信号处理

        thiz->EnterThread();  // 执行线程实际逻辑

        // 线程结束后清理
        if (thiz->m_thread)thiz->m_thread = 0;  // 标记线程无效
        pthread_t thread = pthread_self();  // 获取当前线程ID
        auto it = m_mapThread.find(thread);  // 在map中查找
        if (it != m_mapThread.end())
            m_mapThread[thread] = NULL;  // 清除映射
        pthread_detach(thread);  // 分离线程
        pthread_exit(NULL);  // 退出线程
    }

    // 信号处理函数（静态方法，处理SIGUSR1和SIGUSR2）
    static void Sigaction(int signo, siginfo_t* info, void* context)
    {
        if (signo == SIGUSR1) {  // 处理暂停信号
            pthread_t thread = pthread_self();  // 获取当前线程ID
            auto it = m_mapThread.find(thread);  // 查找线程对象
            if (it != m_mapThread.end()) {
                if (it->second) {  // 线程对象有效
                    // 循环等待，直到暂停标志被清除或线程被终止
                    while (it->second->m_bpaused) {
                        if (it->second->m_thread == 0) {  // 线程已被标记为停止
                            pthread_exit(NULL);  // 退出线程
                        }
                        usleep(1000);  // 休眠1ms，减少CPU占用
                    }
                }
            }
        }
        else if (signo == SIGUSR2) {  // 处理终止信号
            pthread_exit(NULL);  // 直接退出线程
        }
    }

    // 线程实际执行逻辑（调用绑定的函数对象）
    void EnterThread() {
        if (m_function != NULL) {  // 函数对象有效
            int ret = (*m_function)();  // 执行函数
            if (ret != 0) {  // 执行出错时打印日志
                printf("%s(%d):[%s]ret = %d\n", __FILE__, __LINE__, __FUNCTION__);
            }
        }
    }

private:
    CFunctionBase* m_function;  // 线程执行的函数对象（基类指针）
    pthread_t m_thread;  // 线程ID
    bool m_bpaused;  // 暂停标志（true：暂停；false：运行）
    static std::map<pthread_t, CThread*> m_mapThread;  // 静态map，关联线程ID与对象指针
};