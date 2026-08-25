#ifndef EVENTLOOPTHREADPOOL
#define	EVENTLOOPTHREADPOOL
 
#include "noncopyable.h"

#include <functional>
#include <memory>
#include <vector>
#include <string>

class EventLoop;
class EventLoopThread;

//EventLoopThread线程池
class EventLoopThreadPool : Noncopyable
{
public:
	using ThreadInitCallback = std::function<void(EventLoop*)>;

	EventLoopThreadPool(EventLoop* baseLoop,const std::string &nameArg);
	~EventLoopThreadPool();

	//设置线程数量
	void setThreadNum(int numThreads){ numThreads_ = numThreads; }
	//开启线程循环
	void start(const ThreadInitCallback &cb = ThreadInitCallback());

	//如果工作在多线程中 baseLoop 默认以轮询的方式分配channel给subloop
	EventLoop* getNextLoop();
	
	//获取保存创建线程的所有子线程对应的EventLoop*
	std::vector<EventLoop*> getAllLoops();
	
	//获取线程启动状态
	bool started() const { return started_; }
	const std::string& name() const { return name_; } 
	
private:
	//用户创建的loop 多线程情况下就是 负责监听新连接、分发任务
	//它不属于线程池创建的子线程，不在 threads_ / loops_ 集合里
	EventLoop *baseLoop_;
	std::string name_;
	bool started_; //线程池启动状态
	int numThreads_;//sub线程数量
	int next_;
	//线程数组只包含sub线程
	std::vector<std::unique_ptr<EventLoopThread>> threads_; //创建线程的数组
	std::vector<EventLoop*> loops_; //保存创建线程的所有子线程对应的EventLoop*指针和threads_ 一一对应
};



#endif
