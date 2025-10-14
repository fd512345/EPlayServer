#pragma once  // 防止头文件重复包含
#include <unistd.h>  // 包含UNIX标准函数定义（如usleep等）
#include <pthread.h>  // 包含POSIX线程库相关函数和类型定义
#include <fcntl.h>  // 包含文件控制相关函数定义（如fcntl）
#include <signal.h>  // 包含信号处理相关函数和类型定义
#include <map>  // 包含STL map容器头文件
#include "Function.h"  // 包含函数包装类相关定义


class CThread  // 线程类，封装了POSIX线程的创建、暂停、停止等操作
{
public:
    // 功能：默认构造函数，初始化成员变量
    CThread() {
        m_function = NULL;  // 初始化函数指针为空
        m_thread = 0;  // 初始化线程ID为0（无效线程）
        m_bpaused = false;  // 初始化暂停标志为false（不暂停）
    }

    // 功能：带参构造函数，通过函数和参数创建线程函数对象
    template<typename _FUNCTION_, typename... _ARGS_>
    CThread(_FUNCTION_ func, _ARGS_... args)
        :m_function(new CFunction<_FUNCTION_, _ARGS_...>(func, args...))  // 初始化函数对象，绑定传入的函数和参数
    {
        m_thread = 0;  // 初始化线程ID为0（无效线程）
        m_bpaused = false;  // 初始化暂停标志为false（不暂停）
    }

    // 功能：析构函数（空实现）
    ~CThread() {}
public:
    CThread(const CThread&) = delete;  // 禁用拷贝构造函数
    CThread operator=(const CThread&) = delete;  // 禁用赋值运算符
public:
    // 功能：设置线程执行的函数及参数，创建函数对象
    template<typename _FUNCTION_, typename... _ARGS_>
    int SetThreadFunc(_FUNCTION_ func, _ARGS_... args)
    {
        m_function = new CFunction<_FUNCTION_, _ARGS_...>(func, args...);  // 创建函数对象，绑定传入的函数和参数
        if (m_function == NULL)return -1;  // 若创建失败，返回-1
        return 0;  // 成功返回0
    }

    // 功能：启动线程，设置线程属性并创建线程
    int Start() {
        pthread_attr_t attr;  // 线程属性结构体
        int ret = 0;  // 返回值变量
        ret = pthread_attr_init(&attr);  // 初始化线程属性
        if (ret != 0)return -1;  // 初始化失败返回-1
        ret = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);  // 设置线程为可连接状态
        if (ret != 0)return -2;  // 设置失败返回-2
        //ret = pthread_attr_setscope(&attr, PTHREAD_SCOPE_PROCESS);  // 注释：设置线程作用域（未启用）
        //if (ret != 0)return -3;  // 注释：作用域设置失败返回值（未启用）
        ret = pthread_create(&m_thread, &attr, &CThread::ThreadEntry, this);  // 创建线程，指定入口函数和参数
        if (ret != 0)return -4;  // 创建线程失败返回-4
        m_mapThread[m_thread] = this;  // 将线程ID和当前对象指针存入映射表
        ret = pthread_attr_destroy(&attr);  // 销毁线程属性结构体
        if (ret != 0)return -5;  // 销毁失败返回-5
        return 0;  // 成功返回0
    }

    // 功能：暂停或恢复线程（通过SIGUSR1信号控制）
    int Pause() {
        if (m_thread != 0)return -1;  // 若线程ID不为0，返回-1（可能逻辑有误，应为线程有效时才操作）
        if (m_bpaused) {  // 若当前已暂停
            m_bpaused = false;  // 恢复运行（设置标志为false）
            return 0;  // 返回0
        }
        m_bpaused = true;  // 设置暂停标志为true
        int ret = pthread_kill(m_thread, SIGUSR1);  // 向线程发送SIGUSR1信号（触发暂停逻辑）
        if (ret != 0) {  // 发送信号失败
            m_bpaused = false;  // 恢复暂停标志为false
            return -2;  // 返回-2
        }
        return 0;  // 成功返回0
    }

    // 功能：停止线程，尝试join线程，超时则强制终止
    int Stop() {
        if (m_thread != 0) {  // 若线程ID有效
            pthread_t thread = m_thread;  // 保存当前线程ID
            m_thread = 0;  // 重置线程ID为0（标记为无效）
            timespec ts;  // 时间结构体（用于超时设置）
            ts.tv_sec = 0;  // 秒数为0
            ts.tv_nsec = 100 * 1000000;// 纳秒数为100ms（0.1秒）
            int ret = pthread_timedjoin_np(thread, NULL, &ts);  // 尝试在超时时间内join线程
            if (ret == ETIMEDOUT) {  // 若超时
                pthread_detach(thread);  // 分离线程
                pthread_kill(thread, SIGUSR2);  // 发送SIGUSR2信号（触发线程退出）
            }
        }
        return 0;  // 成功返回0
    }

    // 功能：判断线程是否有效（线程ID是否非0）
    bool isValid()const { return m_thread != 0; }  // 线程ID非0则返回true，否则返回false
private:
    // 功能：线程入口函数，设置信号处理并执行线程函数
    static void* ThreadEntry(void* arg) {
        CThread* thiz = (CThread*)arg;  // 将传入的参数转换为CThread对象指针
        struct sigaction act = { 0 };  // 信号处理结构体，初始化为0
        sigemptyset(&act.sa_mask);  // 清空信号集
        act.sa_flags = SA_SIGINFO;  // 设置信号处理标志为带附加信息
        act.sa_sigaction = &CThread::Sigaction;  // 设置信号处理函数
        sigaction(SIGUSR1, &act, NULL);  // 注册SIGUSR1信号的处理函数
        sigaction(SIGUSR2, &act, NULL);  // 注册SIGUSR2信号的处理函数

        thiz->EnterThread();  // 调用线程执行函数

        if (thiz->m_thread)thiz->m_thread = 0;  // 若线程ID有效，重置为0
        pthread_t thread = pthread_self();// 获取当前线程ID（防止stop函数修改m_thread导致错误）
        auto it = m_mapThread.find(thread);  // 在映射表中查找当前线程
        if (it != m_mapThread.end())
            m_mapThread[thread] = NULL;  // 若找到，将映射值设为NULL
        pthread_detach(thread);  // 分离线程
        pthread_exit(NULL);  // 线程退出
    }

    // 功能：信号处理函数，处理SIGUSR1（暂停）和SIGUSR2（退出）信号
    static void Sigaction(int signo, siginfo_t* info, void* context)
    {
        if (signo == SIGUSR1) {  // 若收到SIGUSR1信号（暂停）
            pthread_t thread = pthread_self();  // 获取当前线程ID
            auto it = m_mapThread.find(thread);  // 在映射表中查找当前线程
            if (it != m_mapThread.end()) {  // 若找到
                if (it->second) {  // 若线程对象指针有效
                    while (it->second->m_bpaused) {  // 当暂停标志为true时循环
                        if (it->second->m_thread == 0) {  // 若线程已被标记为无效
                            pthread_exit(NULL);  // 线程退出
                        }
                        usleep(1000);// 休眠1ms（减少CPU占用）
                    }
                }
            }
        }
        else if (signo == SIGUSR2) {// 若收到SIGUSR2信号（退出）
            pthread_exit(NULL);  // 线程退出
        }
    }

    // 功能：线程执行函数，调用绑定的函数对象
    void EnterThread() {//__thiscall
        if (m_function != NULL) {  // 若函数对象有效
            int ret = (*m_function)();  // 调用函数对象
            if (ret != 0) {  // 若函数返回非0（执行出错）
                printf("%s(%d):[%s]ret = %d\n", __FILE__, __LINE__, __FUNCTION__);  // 打印错误信息（缺少ret值输出）
            }
        }
    }
private:
    CFunctionBase* m_function;  // 函数对象指针，指向线程要执行的函数
    pthread_t m_thread;  // 线程ID
    bool m_bpaused;// 暂停标志：true表示暂停，false表示运行
    static std::map<pthread_t, CThread*> m_mapThread;  // 静态映射表，关联线程ID和线程对象指针
};