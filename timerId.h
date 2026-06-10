#ifndef TIMERID
#define TIMERID

//不对外暴露的 id 用来取消定时
//An opaque identifier, for canceling Timer.

#include "copyable.h"

class Timer;

class TimerId : public Copyable
{
public:
	TimerId()
		:timer_(nullptr)
		,sequence_(0)
	{}
	
	TimerId(Timer *timer, int64_t seq)
		:timer_(timer_)
		,sequence_(seq)
	{}

	//默认的复制器、dtor和赋值都是可以的
	//default copy-ctor, dtor and assignment are okay

	friend class TimerQueue;

private: 
	Timer *timer_;
	int64_t sequence_;
};


#endif
