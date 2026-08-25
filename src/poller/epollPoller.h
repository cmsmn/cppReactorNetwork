#ifndef EPOLLPOLLER
#define EPOLLPOLLER

#include "poller.h"

class EPollPoller : public Poller
{             
public:
	EPollPoller(EventLoop* loop);
	//override 显式标记这个函数是重写基类的虚函数
	//如果基类 没有对应的虚函数，编译器直接报错。
	//如果函数签名写错（参数、const、返回值不匹配），编译器报错，不会悄悄变成一个新函数。
	//重写接口
	~EPollPoller() override;
	Timestamp poll(int timeoutMs, ChannelList *activeChannels) override;
	void updateChannel(Channel *channel) override;
	void removeChannel(Channel *channel) override;

private:
	static const int kInitEventListSize = 16;

	using EventList = std::vector<struct epoll_event> ;
	
	//填写活跃的链接	
	void fillActiveChannels(int numEvents,ChannelList *activeChannels) const;

	//更新channel
	void update(int operation, Channel* channel);

	int epollfd_;
	EventList events_;
};
#endif 
