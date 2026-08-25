#include "epollPoller.h"
#include "log.h"
#include "channel.h"

#include <sys/epoll.h>
#include <errno.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>



// channel未添加到poller中
const int KNew = -1;
// channel 添加到poller中
const int KAdded = 1;
// channel 从poller移除
const int KDeleted =2;



EPollPoller::EPollPoller(EventLoop* loop)
	:Poller(loop)
	// epoll_create1(EPOLL_CLOEXEC) exec执行时自动关闭epollfd，防止fd泄露；fork依然会复制该fd
	,epollfd_(::epoll_create(EPOLL_CLOEXEC))
	,events_(kInitEventListSize)
{
	if(epollfd_ < 0)
	{
		//epoll都要创建失败直接退出程序
		int err = errno;
		LOG_FATAL("EPollPoller::EPollPoller errno=%d epoll_createn \n",err);
	}
}

EPollPoller::~EPollPoller()
{
	::close(epollfd_);
}

void EPollPoller::fillActiveChannels(int numEvents,ChannelList *activeChannels) const
{
	for (int i = 0; i < numEvents; ++i)
	{
		Channel *channel = static_cast<Channel*>(events_[i].data.ptr);
		channel->set_revents(events_[i].events);
		activeChannels->push_back(channel);
	}
}


Timestamp EPollPoller::poll(int timeoutMs, ChannelList *activeChannels)
{

	LOG_DEBUG("EPollPoller::poll fd total count=%d \n",channels_.size());

	int numEvents = epoll_wait(epollfd_
		,events_.data()//&(*(events_.begin()))
		,static_cast<int>(events_.size())
		,timeoutMs);
	
	int savedErrno = errno;
	Timestamp now(Timestamp::now());
	if(numEvents > 0)
	{

		LOG_DEBUG("EPollPoller::poll events happened numEvents=%d \n", numEvents);

		fillActiveChannels(numEvents, activeChannels);
		if(static_cast<size_t>(numEvents) == events_.size())
		{
			events_.resize(events_.size()*2);
		}
		
	}
	else if(numEvents == 0)
	{
		LOG_DEBUG("EPollPoller::poll nothing happened \n");
	}
	else
	{
		if(savedErrno != EINTR)
		{
			errno = savedErrno;
			LOG_ERROR("EPollPoller::poll poll errno=%d \n", errno);
		}
	}
	return now;
}

//updateChannel removeChannel 什么时候触发的 
//在channel里调用eventloop在调用Poller的 up和re方法
void EPollPoller::updateChannel(Channel *channel)
{
	const int index = channel->index();

	LOG_INFO("EPollPoller::updateChannel fd=%d events=%d index=%d \n", 
			channel->fd(), channel->events(), index);

	//判断channel的 状态未添加和删除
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
		assert(channels_.find(fd) != channels_.end());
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

	LOG_INFO("EPollPoller::removeChannel fd=%d \n", fd);

	assert(channels_.find(fd) != channels_.end());
	assert(channels_[fd] == channel);
	assert(channel->isNoneEvent());
	int index = channel->index();
	assert(index == KAdded || index == KDeleted);
	size_t n = channels_.erase(fd);
	(void)n;
	assert(n == 1);
	if(index == KAdded)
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
	event.data.ptr = channel;
	int fd = channel->fd();
	if(::epoll_ctl(epollfd_, operation, fd, &event) < 0)
	{
		if(operation == EPOLL_CTL_DEL)
		{
			LOG_ERROR("EPollPoller::epoll_ctl operation==EPOLL_CTL_DEL fd=%d", fd);
		}
		else
		{
			LOG_FATAL("EPollPoller::epoll_ctl Node registration epoll failed fd=%d", fd);
		}
	}
}


