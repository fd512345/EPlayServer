#include "Thread.h"


static std::map<pthread_t, CThread*> m_mapThread;  // 静态成员变量，用于存储 pthread_t 类型的线程 ID 与对应的 CThread* 类型的线程对象指针的映射关系
