#include "poller.h"
#include "epollPoller.h"

#include <stdlib.h>

Poller* Poller::newDefaultPoller(EventLoop* loop)
{
	if(::getenv("MUDUO_USE_POLL"))
  	{
  		return NULL;//new PollPoller(loop);
  	}
  	else
  	{
		
    		return new EPollPoller(loop);
  	}
}
