#include "timerQueue_cpp11.h"
#include "log.h"
#include "eventLoop.h"
#include "timerId.h"
#include "timer.h"

#include <sys/timerfd.h>
#include <string.h>

//创建时间事件fd
int createTimerfd()
{
	int timerfd = ::timerfd_create(CLOCK_MONOTONIC,
					TFD_NONBLOCK | TFD_CLOEXEC);
	if(timerfd < 0)
	{
		LOG_FATAL("timerQueue_cpp11.cpp Failed in timerfd_create \n");
	}
	return timerfd;
}

//从现在到when起还有多少时间差
struct timespec howMuchTimeFromNow(Timestamp when)
{
	int64_t microseconds = when.microSecondsSinceEpoch()
				- Timestamp::now().microSecondsSinceEpoch();
	
	//如果计算出的剩余时间小于 100 微秒，就强制设置为 100 微秒
	//防止timerfd_settime接收到一个 0 或者负数的时间值
	//如果设置为 0，定时器会立即到期，导致 EventLoop 陷入死循环，CPU 占用 100%
	if(microseconds < 100)
	{
		microseconds = 100;
	}
	struct timespec ts;
	ts.tv_sec = static_cast<time_t>
		( microseconds / Timestamp::kMicroSecondsPerSecond );
	ts.tv_nsec = static_cast<long>
		( (microseconds % Timestamp::kMicroSecondsPerSecond) * 1000 );
	return ts;
}

//读取定时器到期事件 不然会一直触发读事件
void readTimerfd(int timerfd, Timestamp now)
{
	uint64_t howmany;
	ssize_t n = ::read(timerfd, &howmany, sizeof(howmany));
	LOG_TRACE("43 TimerQueue::handleRead()=%d at=%s \n" , howmany, now.toString());
	if(n != sizeof(howmany))
	{
		LOG_DEBUG("TimerQueue.cpp handleRead() reads=%d bytes instead of 8 \n",
			n);
	}
}

//muduo定时器的设计默认就是触发一次 重复定时逻辑在用户态实现
//muduo 每次定时器到期后，都会重新计算下一次的精确到期时间 
//然后这个函数用计算出来的时间再次设置一次定时器
void resetTimerfd(int timerfd, Timestamp expiration)
{
	struct itimerspec newValue;
	struct itimerspec oldValue;
	bzero(&newValue, sizeof(newValue));
	bzero(&oldValue, sizeof(oldValue));
	newValue.it_value = howMuchTimeFromNow(expiration);
	//参数 fd 模式 新的定时事件 返回老的定时时间
	int ret = ::timerfd_settime(timerfd, 0, &newValue, &oldValue);
	if(ret)
	{
		LOG_ERROR("TimerQueue.cpp timerfd_settime() \n");
	}

}

TimerQueue::TimerQueue(EventLoop *loop)
	:loop_(loop)
	,timerfd_(createTimerfd())
	,timerfdChannel_(loop, timerfd_)
	,timers_()
	,callingExpiredTimers_(false)
{
	timerfdChannel_.setReadCallback
		(std::bind(&TimerQueue::handleRead, this));
	timerfdChannel_.enableReading();
}

TimerQueue::~TimerQueue()
{
	timerfdChannel_.disableAll();
	timerfdChannel_.remove();
	::close(timerfd_);
	for(const Entry& timer : timers_)
	{
		delete timer.second;
	}
}

//runinloop add
TimerId TimerQueue::addTimer(TimerCallback cb, Timestamp when, double interval)
{
	Timer* timer = new Timer(std::move(cb), when, interval);
	loop_->runInLoop(std::bind(&TimerQueue::addTimerInLooop, this, timer));
	return TimerId(timer, timer->sequence());
}

//runinloop cancel
void TimerQueue::cancel(TimerId timerId)
{
	loop_->runInLoop(std::bind(&TimerQueue::cancelInLoop, this, timerId));
}

void TimerQueue::addTimerInLooop(Timer *timer)
{
	bool earliestChanged = insert(timer);
	if(earliestChanged)
	{
		resetTimerfd(timerfd_, timer->expiration());
	}
}

void TimerQueue::cancelInLoop(TimerId timerId)
{
	ActiveTimer timer(timerId.timer_, timerId.sequence_);
	ActiveTimerSet::iterator it = activeTimers_.find(timer);
	if(it != activeTimers_.end())
	{
		size_t n = timers_.erase(Entry(it->first->expiration(), it->first));
		(void)n;
		delete it->first;//cpp14智能指针erase之后直接释放
		activeTimers_.erase(it);
	}
	else if(callingExpiredTimers_)
	{
		//正在执行加入被取消的定时器集合
		cancelingTimers_.insert(timer);
	}
}

//执行回调
void TimerQueue::handleRead()
{
	Timestamp now(Timestamp::now());
	readTimerfd(timerfd_, now);
	
	std::vector<Entry> expired = getExpired(now);
	
	callingExpiredTimers_ = true;
	cancelingTimers_.clear();
	for(const Entry& it : expired)
	{
		it.second->run();
	}
	callingExpiredTimers_ = false;
	
	reset(expired, now);
}

//获取到期时间数组
std::vector<TimerQueue::Entry> TimerQueue::getExpired(Timestamp now)
{
	std::vector<Entry> expired;
	Entry sentry(now, reinterpret_cast<Timer*>(UINTPTR_MAX));
	TimerList::iterator end = timers_.lower_bound(sentry);
	std::copy(timers_.begin(), end, std::back_inserter(expired));
	timers_.erase(timers_.begin(), end);
	
	for(const Entry& it : expired)
	{
		ActiveTimer timer(it.second, it.second->sequence());
		size_t n = activeTimers_.erase(timer);
		(void)n;
	}
	return expired;
}

void TimerQueue::reset(const std::vector<Entry> &expired, Timestamp now)
{
	Timestamp nextExpire;
	for(const Entry& it : expired)
	{
		ActiveTimer timer(it.second, it.second->sequence());
	
		if(it.second->repeat() && 
			cancelingTimers_.find(timer) == cancelingTimers_.end())
		{
			//是重复定时器而且列表没有 插入
			it.second->restart(now);
			insert(it.second);
		}
		else
		{
			//这里在性能瓶颈时有优化点
			delete it.second; //还是智能释放这一块
		}
	}
	if(!timers_.empty())
	{                   
		nextExpire = timers_.begin()->second->expiration();     
        }   
                                    
	if(nextExpire.valid())
	{                   
		resetTimerfd(timerfd_, nextExpire);
	}  
}

bool TimerQueue::insert(Timer* timer)
{
	bool earliestChanged = false;
	Timestamp when = timer->expiration();
	TimerList::iterator it = timers_.begin();
	if(it == timers_.end() || when < it->first)
	{	
		//第一次和定时时间小于当前最小定时
		//重新设置定时器
		earliestChanged = true;
	}
	{
		std::pair<TimerList::iterator, bool> result 
			= timers_.insert(Entry(when, timer));
		(void)result;
			
	}
	{
		std::pair<ActiveTimerSet::iterator, bool> result
			= activeTimers_.insert(ActiveTimer(timer, timer->sequence()));
		(void)result;
	}
	return earliestChanged;
}
