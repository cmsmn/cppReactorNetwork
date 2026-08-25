#include "eventLoopThread.h" 
#include "eventLoop.h"


EventLoopThread::EventLoopThread(const ThreadInitCallback &cb, const std::string &name)
	:loop_(nullptr)
	,exiting_(false)
	,thread_(std::bind(&EventLoopThread::threadFunc,this), name)
	,mutex_()
	,cond_()
	,callback_(cb)
{}

EventLoopThread::~EventLoopThread()
{
	exiting_ = true;
	if(loop_ != nullptr)
	{
		loop_->quit(); //关闭事件循环
		thread_.join(); //等待线程退出
	}
}

//返回的就是这个线程运行的eventloop的指针
EventLoop* EventLoopThread::startLoop()
{
	thread_.start();
	EventLoop *loop = nullptr;
	{
		std::unique_lock<std::mutex> lock(mutex_);
		while(loop_ == nullptr)
		{
			///为了保证 startLoop 可以返回一个正确的 loop 指针
			//必须在主线程堵塞等传入线程的 threadFunc 执行完 loop 的创建发出通知才能解除主线程堵塞
			//条件变量wait堵塞 释放锁
			cond_.wait(lock);
		}
		loop = loop_;
	}
	return loop;
}

//线程执行函数 这个函数会传入给线程让线程去开启事件循环
void EventLoopThread::threadFunc()
{
	EventLoop loop; //创建一个独立的EventLoop 和上面线程一一对应 one loop per thread

	if(callback_)
	{
		//有设计线程初始化回调就执行
		callback_(&loop);
	}
	
	{
		std::unique_lock<std::mutex> lock(mutex_);
		loop_ = &loop;
		//通知条件变量解除堵塞
		cond_.notify_one();			
	}
	
	loop.loop(); //EventLoop loop -> Poller.poll 开启事件循环

	std::unique_lock<std::mutex> lock(mutex_);	
	loop_= nullptr;
}
