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

//__thread 每一个线程拥有该变量独立实例，线程之间互相看不到对方的副本。 __thread == thread_local（cpp11）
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
		LOG_ERROR("EventLoop;;;createEventfd error:%d \n", err);

	}
	return evtfd;
}

//构造函数
EventLoop::EventLoop()
	:looping_(false)
	,quit_(false)
	,threadId_(CurrentThread::tid()) //获取当前线程id
	,poller_(Poller::newDefaultPoller(this)) //创建poller
	,wakeupFd_(createEventfd()) //创建线程唤醒fd
	,wakeupChannel_(new Channel(this,wakeupFd_)) //Channel封装线程唤醒fd
	,currentActiveChannel_(nullptr)
	,callingPendingFunctors_(false)
	,timerQueue_(new TimerQueue(this))
{
	LOG_DEBUG("EventLoop::EventLoop created=%p in thread=%d \n", this, threadId_);
	if(t_loopInThisThread)
	{
		LOG_FATAL("EventLoop::EventLoop Another EventLoop=%p exists in this thread=%d \n"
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
	LOG_DEBUG("EventLoop::~EventLoop EventLoop=%p of thread=%d destructs in thread=%d"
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
		LOG_ERROR("EventLoop::handleRead reads=%ld bytes instead of 8 \n", n);
	}
}

void  EventLoop::loop()
{
	assert(!looping_);
	assert(isInloopThread());
	looping_ = true;;
	quit_ = false;

	LOG_INFO("EventLoop::loop EventLoop=%p start looping threadid=%d \n", this, threadId_);

	while(!quit_)
	{

		LOG_INFO("EventLoop::loop looping \n");

		activeChannels_.clear();
		pollReturnTime_ = poller_->poll(KPollTimeMs, &activeChannels_);
		for(std::vector<Channel*>::iterator it = activeChannels_.begin();
			it != activeChannels_.end(); ++it)
		{
			currentActiveChannel_ = *it;
			//poller上报就绪的channel集合，依次调用channel处理事件
			//handleEvent内部根据revents_执行对应的回调
			currentActiveChannel_->handleEvent(pollReturnTime_);
		}
		currentActiveChannel_ = nullptr;
		//执行当前EventLoop事件需要处理的回调操作
		//io线程就是 mainloop 收到连接 需要将链接分发给 subloop
		//所以main需要注册一个回调cb 让sub来执行
		doPendingFunctors();
	}
	LOG_INFO("EventLoop::loop loop=%p stop looping \n", this);
	looping_ = false;
}

void EventLoop::quit()
{
	//两种退出状态一种是在自己的线程中退出
	//第二种是在别人的线程中调用自己的退出这种
	//情况下需要唤醒自己的线程 这样while(!quit_)就可以退出事件循环
	//如果不唤醒会影响效率因为线程会堵塞到超时事件返回才能退出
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
		 LOG_ERROR("EventLoop::wakeup writes=%ld bytes instead of 8 \n", n);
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
	//好设计 如果不交换 那就是一直使用pendingFunctors_
	//使用的时候不仅要等待回调的任务处理完还要删除导致锁重
	//而且也会堵塞mianloop向subloop投递任务因为pendingFunctors_是线程不安全的
	//必须要上锁mianloop向subloop也要等待doPendingFunctors锁使用完才能够投递
	//规避死锁：防止锁重入 std::mutex 默认是不可重入的（同一个线程不能连续加两次）
	//如果在锁内执行回调 而回调内部又调用了 runInLoop/queueInLoop，就会尝试再次加同一个mutex_直接死锁。
	//允许回调过程中继续接收新任务 执行回调的过程中 其他线程 甚至当前回调内部 
	//都可以正常往 pendingFunctors_ 里追加新任务 这些新任务会留在原队列里
	//等下一轮 doPendingFunctors 再处理 不会丢失 也不会打断当前批次的执行
 	std::vector<Functor> functors;
	callingPendingFunctors_ = true;
	{
		std::unique_lock<std::mutex> lock(mutex_);
		functors.swap(pendingFunctors_);
	}
	LOG_TRACE("EventLoop::doPendingFunctors doing loop=%p \n", this);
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
































