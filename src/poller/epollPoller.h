#ifndef EPOLLPOLLER
#define EPOLLPOLLER

#include "poller.h"

class EPollPoller : public Poller
{             
public:
	EPollPoller(EventLoop* loop);
	~EPollPoller() override;
	Timestamp poll(int timeoutMs, ChannelList *activeChannels) override;
	void updateChannel(Channel *channel) override;
	void removeChannel(Channel *channel) override;

private:
	static const int kInitEventListSize = 16;

	using EventList = std::vector<struct epoll_event> ;
	
	//填写活跃的链接	
	void fillActiveChannels(int numEvents,ChannelList *activeChannels) const;

	//更新channel通道
	void update(int operation, Channel* channel);

	int epollfd_;
	EventList events_;
};
#endif 
