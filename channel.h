#ifndef CHANNEL
#define CHANNEL

#include "noncopyable.h"
#include "timestamp.h"

#include <functional>
#include <memory>

class Eventloop;

//封装了sockfd和其感兴趣的event 如EPOLLIN EPOLLOUT事件
//还绑定了poller返回具体的事件

class Channel : Noncopyable
{

public:
	using EventCallback = std::function<void()>;
	using ReadEventCallback = std::function<void(Timestamp)>;
	
	Channel(Eventloop *loop, int fd);
	~Channel();
	
	//fd 得到poller通知后 处理事件的句柄
	void handleEvent(Timestamp receiveTime);
	
	//设置回调
	void setReadCallback(ReadEventCallback cb) { readCallback_ = std::move(cb); }
	void setWriteCallback(EventCallback cb) { writeCallback_ = std::move(cb); }
	void setCloseCallback(EventCallback cb) { closeCallback_ = std::move(cb); }
	void setErrorCallback(EventCallback cb) { errorCallback_ = std::move(cb); }

	//防止当channel被手动remove channel还在执行回调操作
	void tie(const std::shared_ptr<void> &obj);

	int fd() const { return fd_; }
	int events() const { return events_; }
	void set_revents(int revt) { revents_ = revt; }
	
	//使能和关闭事件
	void enableReading() { events_ |= kReadEvent; update(); }
	void disableReading() { events_ &= kReadEvent; update(); }
	void enableWriting() {	events_ |= kWriteEvent; update(); }
	void disableWriting() { events_ &= kWriteEvent; update();}
	void disableAll() { events_ = kNoneEvent; update(); }
	
	//返回当前fd的事件状态
	bool isNoneEvent() const { return events_ == kNoneEvent; }
	bool isWriting() const { return revents_ & kWriteEvent;}
	bool isReading() { return events_ & kReadEvent; }
	
	int index() { return index_; }
	void set_index(int idx) { index_ = idx; }

	Eventloop* ownerLoop() const { return loop_; }
	void remove();
private:
	void update();
	void handleEventWithGuard(Timestamp receiveTime);

	static const int kNoneEvent;
	static const int kReadEvent;
	static const int kWriteEvent;
	
	Eventloop *loop_;//事件循环
	const int fd_;//poller监听的对象
	int events_;//注册fd感兴趣的事件
	int revents_;//poller返回具体发生的事件
	int index_;
	
	std::weak_ptr<void> tie_;
	bool tied_;

        //因为Channel里面能够知道fd最终发生的具体事件revets
        //所有他负责调用具体事件的回调操作
        ReadEventCallback readCallback_;
        EventCallback writeCallback_;
        EventCallback closeCallback_;
        EventCallback errorCallback_;
};


#endif
