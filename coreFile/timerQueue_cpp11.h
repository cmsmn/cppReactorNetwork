#ifndef TIMERQUEUE
#define TIMERQUEUE

#include "timestamp.h"
#include "callbacks.h"
#include "channel.h"

#include <set>
#include <vector>

class EventLoop;
class Timer;
class TimerId;

class TimerQueue : Noncopyable
{
public:
	explicit TimerQueue(EventLoop* loop);
	~TimerQueue();

	//安排回调在给定时运行
	//如果间隔小于0.0则重复
	//必须是线程安全的。通常从其他线程调用
	
	//runinloop add
	TimerId addTimer(TimerCallback cb, 
			Timestamp when,
			double interval);
	
	//runinloop cancel
	void cancel(TimerId timerId);


private:
	// FIXME: use unique_ptr<Timer> instead of raw pointers.
	// This requires heterogeneous comparison lookup (N3465) from C++14
	// so that we can find an T* in a set<unique_ptr<T>>.

	// 因为cpp11的设计中 std::set.find 只支持完全相同的类型
	// 对于std::set<std::unique_ptr<Timer>>来说，
	// key_type就是std::unique_ptr<Timer>。
	// 这意味着你只能传一个std::unique_ptr<Timer>给find()，而不能传一个Timer*。
	
	//但是cpp14(N3456)方案解决这个问题支持异构比较查找(如果忘了详细看笔记去)
	//cpp11 版本
	
	using Entry = 		std::pair<Timestamp, Timer*>;
	using TimerList = 	std::set<Entry>; 
	using ActiveTimer =	std::pair<Timer*, int64_t>;
	using ActiveTimerSet =	std::set<ActiveTimer>;
	
	//
	void addTimerInLooop(Timer *timer);
	void cancelInLoop(TimerId timerId);
	// called when timerfd alarms
	void handleRead();
	// move out all expired timers
	std::vector<Entry> getExpired(Timestamp now);
	void reset(const std::vector<Entry> &expired, Timestamp now);
	
	bool insert(Timer *timer);


	EventLoop* loop_; //所在loop
	const int timerfd_; // 时间事件的fd
	Channel timerfdChannel_;// 时间事件fd封装的channel
	TimerList timers_; //按到期时间排序的计时器列表
	
	// for cancel()
	ActiveTimerSet activeTimers_; // 用于快速查找和取消定时器的索引
	bool callingExpiredTimers_; // 是否正在执行到期的定时器回调函数 
	ActiveTimerSet cancelingTimers_; // 正在被取消的定时器集合
};	


#endif
