#include "poller.h"

#include <stdlib.h>

Poller* Poller::newDefaultPoller(EventLoop* loop)
{
	if(::getenv("MUDUO_USE_POLL"))
  	{
  		return NULL;//new PollPoller(loop);
  	}
  	else
  	{
    		return NULL;//new EPollPoller(loop);
  	}
}
