#ifndef LOG
#define LOG

#include "noncopyable.h"


#include <string>

//定义日志级别 
//INFO 正常的软件流程输出
//ERROR 不影响软件运行的错误
//FATAL 重大错误软件无法向下运行
//DEBUG 调试信息

enum logLevel
{
	INFO,
	ERROR,
	FATAL,
	DEBUG
};

//输出一个日志类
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
}
 

#endif
