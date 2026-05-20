#include "eventLoop.h"
#include "log.h"
#include "poller.h"
#include "channel.h"

#include <unistd.h>
#include <fcntl.h>
#include <sys/eventfd.h>
#include <error.h>

//防止一个线程创建多个EvetLoop
__thread EvetLoop *t_loopInThisThread = nullptr;

//定义默认的 poller IO复用接口超时时间
const int KPollTimeMs = 10000;

//创建wakeupfd 用来唤醒subEvetLoop处理新来的channel
int createEventfd()
{
	int evtfd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
	if(evtfd < 0)
	{
		int err = errno;
		LOG_FATAL("eventfd error:%d \n", err);

	}
	return evtfd;
}

//构造函数
EvetLoop::EvetLoop()
	:looping_(false)
	,quit_(false)
	,callingPendingFunctors_(false)
	,threadId_(CurrentThread::tid())
	,poller_(Poller::newDefaultPoller(this))
	,wakeupFd_(createEventfd())
	,wakeupChannel_(new Channel(this,wakeupFd_))
	,currentActiveChannel_(nullptr)
{
	LOG_DEBUG("EventLoop created %p in thread %d \n", this, threadId_);
	if(t_loopInThisThread)
	{
		LOG_FATAL("Another EventLoop %p exists in this thread %d \n"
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

EvetLoop::~EvetLoop()
{
	LOG_DEBUG("EventLoop %p of thread  %d destructs in thread %d"
		, this, threadId_, CurrentThread::tid());
	wakeupChannel_->disableAll();
	wakeupChannel_->remove();
	::close(wakeupFd_);
	t_loopInThisThread = nullptr;
}

void EvetLoop::handleRead()
{
	uint64_t one = 1;
	ssize_t n = ::read(wakeupFd_, &one, sizeof(one));
	if(n != sizeof(one))
	{
		LOG_ERROR("EventLoop::handleRead() reads %d bytes instead of 8 \n", n);
	}
}

void  EventLoop::loop()
{
	assert(!looping_);
	assert(isInloopThread());
	looping_ = true;;
	quit_ = false;
	LOG_INFO("EventLoop %p start looping \n", this);
	while(!quit_)
	{
		activeChannels_.clear();
		pollReturnTime_ = poller_->loop(KPollTimeMs, &activeChannels_);
		for(std::vector<Channel*>::iterator it = activeChannels_.begin();
			it != activeChannels_.end(); ++it)
		{
			Channel* channel = *it;
			currentActiveChannel_ = channel;
			// poller监听那些channel发生事件 然后上报给EventLoop
			// 通知channel处理事件
			currentActiveChannel_->handleEvent(pollReturnTime);
		}
		//执行当前EventLoop事件需要处理的回调操作
		//io线程就是 mainloop 收到连接 需要将链接分发给 subloop
		//所以main需要注册一个回调cb 让sub来执行
		doPendingFunctors();
	}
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
