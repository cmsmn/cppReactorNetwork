#include "poller.h"
#include "epollPoller.h"

#include <stdlib.h>
//作为基类不应该拥有派生类的具体实现所以
//获取IO复用模式的具体实现 应该独立出来在一个新的cpp文件实现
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
