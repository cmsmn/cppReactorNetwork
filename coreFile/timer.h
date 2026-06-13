#ifndef TIMER
#define TIMER

#include "noncopyable.h"
#include "callbacks.h"
#include "timestamp.h"

#include <atomic>

class Timer : Noncopyable
{
public:
	Timer(TimerCallback cb, Timestamp when, double interval)
		:callback_(std::move(cb))
		,expiration_(when)
		,interval_(interval)
		,repeat_(interval > 0.0)
		,sequence_(++s_numCreated_)
	{}	

	void run() const { callback_() ; }
	
	Timestamp expiration () const { return expiration_; }
	bool repeat() const { return repeat_; }
	int64_t sequence() const { return sequence_; }
	
	void  restart(Timestamp now);
	
	static int64_t numCreated(){ return s_numCreated_.load(); }
	



private:
	const TimerCallback callback_;//定时器回调
	Timestamp expiration_; //绝对过期时间
	const double interval_; //重复间隔
	const bool repeat_; //是否是重复定时器
	const int64_t sequence_; //全局唯一序列号
	
	static std::atomic<int64_t> s_numCreated_; //原子计数器生成系列号
};

#endif
