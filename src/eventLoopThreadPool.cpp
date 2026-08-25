#include "eventLoopThreadPool.h"
#include "eventLoopThread.h"
#include "log.h"


EventLoopThreadPool::EventLoopThreadPool(EventLoop* baseLoop,const std::string &nameArg)
	:baseLoop_(baseLoop)
	,name_(nameArg)
	,started_(false)
	,numThreads_(0)
	,next_(0)
{
}

EventLoopThreadPool::~EventLoopThreadPool()
{

}

void EventLoopThreadPool::start(const ThreadInitCallback &cb)
{
	started_ = true;

	for(int i = 0; i < numThreads_; ++i)
	{
		char buf[name_.size() + 32];
		snprintf(buf, sizeof(buf), "%s%d", name_.c_str(), i);
		EventLoopThread* t = new EventLoopThread(cb, buf);
		threads_.push_back(std::unique_ptr<EventLoopThread>(t));
		//底层创建线程 绑定一个eventLoop 并返回loop的地址
		loops_.push_back(t->startLoop());
		
		if(loops_[i] == nullptr)
		{
			LOG_FATAL("EventLoopThreadPool::start loops_[i] == nullptr \n");
		}
		else
		{
			LOG_INFO("EventLoopThreadPool::start yes \n");
		}	
	}

	if(numThreads_ == 0 && cb)
	{
		LOG_INFO("EventLoopThreadPool::start Single thread using baseloop \n");
		cb(baseLoop_);
	}
}

EventLoop* EventLoopThreadPool::getNextLoop()
{
	EventLoop* loop = baseLoop_; 
	if(!loops_.empty())
	{
		loop = loops_[next_];
		next_++;
		if(static_cast<size_t>(next_) >= loops_.size())
		{
			next_ = 0;
		}
	}
	return loop;
}

std::vector<EventLoop*> EventLoopThreadPool::getAllLoops()
{
	if(loops_.empty())
	{
		//如果为空代表只有一个baseLoop_ 所以创建一个大小返回去就行
		return std::vector<EventLoop*>(1, baseLoop_);
	}
	else
	{
		// 在多线程模式下getAllLoops()返回的loops_数组只包含sub loop不包含 baseLoop_
		return loops_;
	}
}
