#include "timestamp.h"

#include <sys/time.h>

Timestamp::timestamp()
	:microSecondsSinceEpoch_(0)
{
}

Timestamp::Timestamp(int64_t microSecondsSinceEpoch)
	:microSecondsSinceEpoch_(microSecondsSinceEpoch_)
{
}

Timestamp::Timestamp now()
{
	struct timeval tv;
	gettimeofday(&tv, NULL);
	int64_t seconds = tv.tv_sec;
	return Timestamp(seconds * kMicroSecondsPerSecond +tv.tv_nsec);
}

Timestamp::std::string toString() const
{

}
