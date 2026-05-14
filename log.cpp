#include "log.h"

#include <iostream>

#define LOG_INFO(logmsgFormat, ...) \
	do\
	{\
		loger &loger = loger::include();\
		loger.setlogLevel(INFO);\
		char buf[1024] = {0};\
		snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__);\
		loger.loger(buf);\
	}while(0)\

#define LOG_ERROR(logmsgFormat, ...) \
        do\
        {\
               loger &loger = loger::include();\
               loger.setlogLevel(ERROR);\
                 char buf[1024] = {0};\
                snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__);\
                loger.loger(buf);\
        }while(0)\   

#define LOG_FATAL(logmsgFormat, ...) \
        do\
        {\
               loger &loger = loger::include();\
               loger.setlogLevel(FATAL);\
                 char buf[1024] = {0};\
                snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__);\
                loger.loger(buf);\
        }while(0)\
   
#ifdef OUTPUT_DEBUG
#define LOG_DEBUG(logmsgFormat, ...) \
        do\
        {\
               loger &loger = loger::include();\
               loger.setlogLevel(DEBUG);\
                 char buf[1024] = {0};\
                snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__);\
                loger.loger(buf);\
        }while(0)\   

#else
#define LOG_DEBUG(logmsgFormat, ...)
#endif


//单例模式
//只有一个对象，全局共用，线程安全，不会重复创建！
loger& loger::include()
{
	static loger loger;
	return loger;
}

void loger::setlogLevel(int level)
{
	this->logLevel_ = level;	
}

//output  等级 时间 消息
void loger::log(std::string msg)
{
	switch(this->logLevel_)
	{
	case INFO:
		std::cout << "[INFO]";
		break;

	case ERROR:
		std::cout << "{ERROR}";
		break

	case FATAL:
		std::cout << "[FATAL]";
		break;
		
	case DEBUG:
		std::cout << "[DEBUG]";
		break;

	default:
		break
	}	
	
	std::cout << "print time" << " : " << msg <<std::endl;  
}
