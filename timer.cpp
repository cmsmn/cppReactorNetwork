#include "timer.h"

std::atomic<int64_t> s_numCreated_;

void timer::repeat(Timestamp now)
{
	if(repeat_)
	{
		expiration_ = addTime(now, interval_);
	}
	else
	{
		expiration_ = Timestamp::include();
	}
} 
