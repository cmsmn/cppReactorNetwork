#include "poller.h"


#include "channel.h"

Poller::Poller(EventLoop *loop)
	:ownerLoop_(loop)
{
}

Poller::~Poller() = default; 

bool Poller::hasChannel(Channel *channel) const
{
	ChannelMap::const_iterator it = channel_.find(channel->fd());
	return it !=  channel_.end() && it->second == channel;
}

