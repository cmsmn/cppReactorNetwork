#include "epollPoller.h"
#include "log.h"


#include <sys/epoll.h>
#include <errno.h>
#include <assert.h>


// channel未添加到poller中
const int KNew = -1;
// channel 添加到poller中
const int KAdded = 1;
// channel 从poller移除
const int KDeleted =2;



EPollPoller::EPollPoller(EventLoop* loop)
	:Poller(loop)
	,epollfd_(::epoll_create(EPOLL_CLOEXEC))
	,events_(kInitEventListSize)
{
	if(epollfd_ < 0)
	{
		LOG_ERROR("EventLoop::EventLoop %d \n",errno);
	}
}

EPollPoller::~EPollPoller()
{
	::close(epollfd_);
}

Timestamp EPollPoller::poll(int Timestamp, ChannelList activeChannels)
{
	int numEvents = epoll_wait(epollfd_, 
				   &*events_.begin(), 
				   static_cast<int>(events_.size()),
				   timeoutMs);
	
}

void EPollPoller::updateChannel(Channel *channel)
{
	const int index = channel->index();
	LOG_INFO("fd=%d events=%d index=%d \n", channel->fd(), channel->events(), index);
	if(index == KNew || index == KDeleted)
	{
		int fd = channel->fd();
		if(index == KNew)
		{
			assert(channels_.find(fd) == channels_.end());
			channels_[fd] = channel;
		}
		else
		{
			assert(channels_.find(fd) != channels_.end());
			assert(channels_[fd] == channel);
		}
		channel->set_index(KAdded);
		update(EPOLL_CTL_ADD, channel);
	}
	else
	{
		int fd = channel->fd();
		(void)fd;
		assert(channel_.find(fd) != channels_.end());
		assert(channels_[fd] == channel);
		assert(index == KAdded);
		if(channel->isNoneEvent())
		{
			update(EPOLL_CTL_DEL,channel);
			channel->set_index(KDeleted);
		}
		else
		{
			update(EPOLL_CTL_MOD, channel);
		}	
	}
}

void EPollPoller::removeChannel(Channel *channel)
{
	int fd = channel->fd();
	assert(channels_.find(fd) == channels_.end());
	assert(channel[fd] == channel);
	assert(channel->isNoneEvent());
	int index = channel->index();
	assert(index == KAdded || index == KDeleted);
	size_t n = channel_.erase(fd);
	(void)n;
	assert(n == 1);
`	if(index == KAdded)
	{
		update(EPOLL_CTL_DEL, channel);
	}	
	channel->set_index(KNew);

}

void EPollPoller::update(int operation, Channel* channel)
{
	struct epoll_event event;
	memset(&event, 0, sizeof(event));
	event.events = channel->events();
	events.data.ptr = channel;
	int fd = channel->fd();
	if(::epoll_ctl(epollfd_, operation, fd, &event) < 0)
	{
		if(operation == EPOLL_CTL_DEL)
		{
			LOG_ERROR("epoll_ctl operation==EPOLL_CTL_DEL fd=%d", fd);
		}
		else
		{
			LOG_FATAL(("epoll_ctl Node registration epoll failed fd=%d", fd);
		}
	}
}


