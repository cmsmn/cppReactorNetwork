#ifndef LOG
#define LOG

#include "noncopyable.h"


#include <string>

//定义日志级别 
//INFO 正常的软件流程输出
//ERROR 不影响软件运行的错误
//FATAL 重大错误软件无法向下运行
//DEBUG 调试信息

//日记等级
enum logLevel
{
	INFO, //打印消息
	ERROR, //错误信息
	FATAL, //崩溃信息
	DEBUG, //调试信息
	TRACE //活动信息
};

//输出一个日志类（单例模式）
class loger : Noncopyable
{
public:
	//获取日记唯一的实例对象
	static loger& instance();	

	//设置日记级别
	void setlogLevel(int level);

	//写日记
	void log(std::string msg);

private:
	int logLevel_;
	loger(){}
};

//##__VA_ARGS__ 编译器其提供获取可变参宏
#ifdef OUTPUT_INFO
#define LOG_INFO(logmsgFormat, ...) \
	do\
	{\
               loger &loger = loger::instance();\
               loger.setlogLevel(INFO);\
               char buf[1024] = {0};\
               snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__);\
               loger.log(buf);\
        }while(0)\

#else
#define LOG_INFO(logmsgFormat, ...)
#endif

#define LOG_ERROR(logmsgFormat, ...) \
        do\
        {\
               loger &loger = loger::instance();\
               loger.setlogLevel(ERROR);\
               char buf[1024] = {0};\
               snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__);\
               loger.log(buf);\
        }while(0)\

#define LOG_FATAL(logmsgFormat, ...) \
        do\
        {\
               loger &loger = loger::instance();\
               loger.setlogLevel(FATAL);\
               char buf[1024] = {0};\
               snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__);\
               loger.log(buf);\
	       exit(-1);\
        }while(0)\



#define CHECK_NOTNULL(val) \
	CheckNotNull(__FILE__, __LINE__, " ' "#val" ' Must be non NULL", (val))
template <typename T>
T* CheckNotNull(const char* file, int line, const char* names, T* ptr)
{
        if(ptr == NULL)
        {
                LOG_FATAL("file:%s line:%d names:%s \n", file, line, names);
        }
        return ptr;
}


 
#ifdef OUTPUT_DEBUG
#define LOG_DEBUG(logmsgFormat, ...) \
        do\
        {\
               loger &loger = loger::instance();\
               loger.setlogLevel(DEBUG);\
               char buf[1024] = {0};\
               snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__);\
               loger.log(buf);\
        }while(0)\

#else
#define LOG_DEBUG(logmsgFormat, ...)
#endif


#ifdef OUTPUT_TRACE
#define LOG_TRACE(logmsgFormat, ...) \
        do\
        {\
               loger &loger = loger::instance();\
               loger.setlogLevel(TRACE);\
               char buf[1024] = {0};\
               snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__);\
               loger.log(buf);\
        }while(0)\
 
#else
#define LOG_TRACE(logmsgFormat, ...)
#endif 

#endif
