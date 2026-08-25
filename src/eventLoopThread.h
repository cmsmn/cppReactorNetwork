#ifndef EVENTLOOPTHREAD
#define EVENTLOOPTHREAD

#include "noncopyable.h"
#include "thread.h"

#include <functional>
#include <mutex>
#include <condition_variable>



class EventLoop;

//让线程绑定在eventloop上
class EventLoopThread : Noncopyable
{
public:
	//线程初始化函数
	using ThreadInitCallback = std::function<void(EventLoop*)>;
	
	EventLoopThread(const ThreadInitCallback &cb = ThreadInitCallback(),
			const std::string &name = std::string());

	~EventLoopThread();

	//开启循环
	EventLoop* startLoop();


private:
	void threadFunc();	

	EventLoop* loop_; //所在loop
	bool exiting_; //退出判断
	Thread thread_; //所持有的线程
	std::mutex mutex_; //锁
	std::condition_variable cond_; //cpp的条件变量逻辑和liunx一样线程同步
	ThreadInitCallback callback_; //
};


#endif
