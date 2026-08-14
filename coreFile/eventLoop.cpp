#include "eventLoop.h"
#include "log.h"
#include "poller.h"
#include "channel.h"
#include "timerQueue_cpp11.h"

#include <unistd.h>
#include <fcntl.h>
#include <sys/eventfd.h>
#include <error.h>
#include <memory>
#include <cassert>

//防止一个线程创建多个EventLoop
__thread EventLoop *t_loopInThisThread = nullptr;

//定义默认的 poller IO复用接口超时时间
const int KPollTimeMs = 10000;

//创建wakeupfd 用来唤醒subEvetLoop处理新来的channel
int createEventfd()
{
	int evtfd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
	if(evtfd < 0)
	{
		int err = errno;
		LOG_ERROR("EventLoop.cpp eventfd error:%d \n", err);

	}
	return evtfd;
}

//构造函数
EventLoop::EventLoop()
	:looping_(false)
	,quit_(false)
	,threadId_(CurrentThread::tid())
	,poller_(Poller::newDefaultPoller(this))
	,wakeupFd_(createEventfd())
	,wakeupChannel_(new Channel(this,wakeupFd_))
	,currentActiveChannel_(nullptr)
	,callingPendingFunctors_(false)
	,timerQueue_(new TimerQueue(this))
{
	LOG_DEBUG("EventLoop.cpp created=%p in thread=%d \n", this, threadId_);
	if(t_loopInThisThread)
	{
		LOG_FATAL("EventLoop.cpp Another EventLoop=%p exists in this thread=%d \n"
			, t_loopInThisThread, threadId_);
	}
	else
	{
		t_loopInThisThread = this;
	}

	//设置wakeupFd的事件类型以及之后发生事件的回调操作
	wakeupChannel_->setReadCallback(std::bind(&EventLoop::handleRead, this));
	//每一个EventLoop都将监听wakeupChannel_的epollin读事件了
	wakeupChannel_->enableReading();
}

EventLoop::~EventLoop()
{
	LOG_DEBUG("EventLoop.cpp EventLoop=%p of thread=%d destructs in thread=%d"
		, this, threadId_, CurrentThread::tid());
	wakeupChannel_->disableAll();
	wakeupChannel_->remove();
	::close(wakeupFd_);
	t_loopInThisThread = nullptr;
}

void EventLoop::handleRead()
{
	uint64_t one = 1;
	ssize_t n = ::read(wakeupFd_, &one, sizeof(one));
	if(n != sizeof(one))
	{
		LOG_ERROR("EventLoop.cpp handleRead() reads=%ld bytes instead of 8 \n", n);
	}
}

void  EventLoop::loop()
{
	assert(!looping_);
	assert(isInloopThread());
	looping_ = true;;
	quit_ = false;
	LOG_INFO("EventLoop.cpp EventLoop=%p start looping threadid=%d \n", this, threadId_);
	while(!quit_)
	{
		//LOG_INFO("EventLoop.cpp looping \n");
		activeChannels_.clear();
		pollReturnTime_ = poller_->poll(KPollTimeMs, &activeChannels_);
		for(std::vector<Channel*>::iterator it = activeChannels_.begin();
			it != activeChannels_.end(); ++it)
		{
			Channel* channel = *it;
			currentActiveChannel_ = channel;
			// poller监听那些channel发生事件 然后上报给EventLoop
			// 通知channel处理事件
			currentActiveChannel_->handleEvent(pollReturnTime_);
		}
		currentActiveChannel_ = nullptr;
		//执行当前EventLoop事件需要处理的回调操作
		//io线程就是 mainloop 收到连接 需要将链接分发给 subloop
		//所以main需要注册一个回调cb 让sub来执行
		doPendingFunctors();
	}
	LOG_INFO("EventLoop.cpp loop=%p stop looping \n", this);
	looping_ = false;
}

void EventLoop::quit()
{
	quit_ = true;
	if(!isInloopThread())
	{
		wakeup();
	}
}


void EventLoop::runInLoop(Functor cb)
{
	if(isInloopThread()) //在当前loop线程执行cb
	{
		cb();
	}
	else //不在当前线程执行 cb  就需要唤醒loop所在线程 执行cb
	{
		queueInLoop(std::move(cb));
	}
}

void EventLoop::queueInLoop(Functor cb)
{
	{
		std::unique_lock<std::mutex> lock(mutex_);
		pendingFunctors_.emplace_back(cb);
	}
	
	//唤醒响应需要执行上面回调操作的loop线程
	if(!isInloopThread() || callingPendingFunctors_) 
	{
		wakeup(); //唤醒loop所在线程
	}
}

//用来唤醒loop所在线程的 向wakeupFd_写一个数据
//wakeChannel就发生读事件 当前loop线程就被唤醒
void EventLoop::wakeup()
{
	uint64_t one = 1;
	ssize_t n = ::write(wakeupFd_, &one, sizeof(one));
	if(n != sizeof(one))
	{
		 LOG_ERROR("EventLoop.cpp wakeup() writes=%ld bytes instead of 8 \n", n);
	}
}

void EventLoop::updateChannel(Channel *channel)
{
	poller_->updateChannel(channel);
}

void EventLoop::removeChannel(Channel *channel)
{
	poller_->removeChannel(channel);
}

bool EventLoop::hasChannel(Channel *channel)
{
	return poller_->hasChannel(channel);	
}

void EventLoop::doPendingFunctors()
{
 	std::vector<Functor> functors;
	callingPendingFunctors_ = true;
	{
		std::unique_lock<std::mutex> lock(mutex_);
		functors.swap(pendingFunctors_);
	}
	LOG_TRACE("EventLoop.cpp doPendingFunctors doing loop=%p \n", this);
	for(std::vector<Functor>::iterator it = functors.begin();
		it != functors.end(); ++it)
	{
		(*it)(); //执行当前loop需要执行的回调操作
	}
	callingPendingFunctors_ = false;
}

//timers

TimerId EventLoop::runAt(Timestamp time, TimerCallback cb)
{
	return timerQueue_->addTimer(std::move(cb), time, 0.0);
}

TimerId EventLoop::runAfter(double delay, TimerCallback cb)
{
	Timestamp time(addTime(Timestamp::now(), delay));
	return runAt(time, std::move(cb));	
}

TimerId EventLoop::runEvery(double interval, TimerCallback cb)
{
	Timestamp time(addTime(Timestamp::now(), interval));
	return timerQueue_->addTimer(std::move(cb), time, interval);
}

void EventLoop::cancel(TimerId timerId)
{
	return timerQueue_->cancel(timerId);
}
































