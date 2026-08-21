#include "log.h"
#include "timestamp.h"

#include <iostream>

//单例模式
//只有一个对象，全局共用，线程安全，不会重复创建！
loger& loger::instance()
{
	//懒汉式单例模式
	static loger log;
	return log;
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
		break;

	case FATAL:
		std::cout << "[FATAL]";
		break;
		
	case DEBUG:
		std::cout << "[DEBUG]";
		break;

	case TRACE:
		std::cout << "[TRACE]"; 
	
	default:
		break;
	};	
	
	std::cout << Timestamp::now().toString() << " : " << msg <<std::endl;  
}
