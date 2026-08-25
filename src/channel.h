#ifndef CHANNEL
#define CHANNEL

#include "noncopyable.h"
#include "timestamp.h"

#include <functional>
#include <memory>

class EventLoop;

//封装了sockfd和其感兴趣的event 如EPOLLIN EPOLLOUT事件
//还绑定了poller返回具体的事件
class Channel : Noncopyable
{
public:
	//事件回调
	using EventCallback = std::function<void()>;
	//只读事件回调
	using ReadEventCallback = std::function<void(Timestamp)>;
	
	Channel(EventLoop *loop, int fd);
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
	
	//启用和关闭事件
	//关注读事件
	void enableReading() { events_ |= kReadEvent; update(); }
	//取消关注读事件
	void disableReading() { events_ &= ~kReadEvent; update(); }
	//关注写事件
	void enableWriting() {	events_ |= kWriteEvent; update(); }
	//取消关注写事件
	void disableWriting() { events_ &= ~kWriteEvent; update();}
	//取消关注所有事件
	void disableAll() { events_ = kNoneEvent; update(); }
	
	//返回当前fd的事件状态
	//是否什么事件都没关注
	bool isNoneEvent() const { return events_ == kNoneEvent; }
	//是否在关注读事件
	bool isWriting() const { return revents_ & kWriteEvent;}
	//是否在关注写事件
	bool isReading() { return events_ & kReadEvent; }
	

	int index() { return index_; }
	void set_index(int idx) { index_ = idx; }

	//返回自己所在的事件循环
	EventLoop* ownerLoop() const { return loop_; }

	//在Channel所属的EventLoop 中 把当下的Channel删除
	void remove();
private:
	//当改变Channel所表示的events_事件后 
	//update负责在poller里面更改fd对应的事件epoll_ctl
	void update();
	//根据poller通知的channel发生的具体事件
	//由channel负责具体调用
	void handleEventWithGuard(Timestamp receiveTime);

	//不事件关注任何事件
	static const int kNoneEvent;
	//有事件关注读事件
	static const int kReadEvent;
	//有事件关注写事件
	static const int kWriteEvent;
	
	EventLoop *loop_;//事件循环
	const int fd_;//poller监听的对象
	int events_;//注册fd感兴趣的事件
	int revents_;//poller返回具体发生的事件
	int index_;//在poller的状态
	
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
