#ifndef CHANNEL
#define CHANNEL

#include "noncopyable.h"
#include "timestamp.h"

#include <functional>
#include <memory>

class Evenloop

//封装了sockfd和其感兴趣的event 如EPOLLIN EPOLLOUT事件
//还绑定了poller返回具体的事件

class Channel : Noncopyable
{

public:
	using EventCalllback = std::function<viod()>;
	using ReadEventCalllback = std::function<void()>;
	
	Channel(Evenloop *loop, int fd);
	~Channel();

	void handleEvent(Timestamp receiveTime);

private:
	static const int kNoneEvent;
	static const int kReadEvent;
	static const int kWriteEvent;
	
	Evenloop *loop_;//事件循环
	const int fd_;//poller监听的对象
	int events_;//注册fd感兴趣的事件
	inr revents_;//poller返回具体发生的事件
	int index_;
	
	std::weak_ptr<void> tie_;
	bool tied_;

        //因为Channel里面能够知道fd最终发生的具体事件revets
        //所有他负责调用具体事件的回调操作
        ReadEventCallback readCallback_;
        EventCallback writeCallback_;
        EventCallback closeCallback_;
        EventCallback errorCallback_;
}


#endif
