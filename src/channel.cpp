#include "channel.h"
#include "log.h"
#include "eventLoop.h"

#include <sys/epoll.h>
#include <poll.h>

const int Channel::kNoneEvent = 0;
const int Channel::kWriteEvent = POLLOUT;
const int Channel::kReadEvent = POLLIN | POLLPRI;

Channel::Channel(EventLoop *loop, int fd)
	:loop_(loop)
	,fd_(fd)
	,events_(0)
	,revents_(0)
	,index_(-1)
	,tied_(false)
{
	
}

Channel::~Channel()
{
	
}

// Channel工作时：强引用锁住，不能释放 
// 如果在Channel 工作时TcpConnection析构了 会导致空调用崩溃
// Channel工作完：强引用消失，允许释放
void Channel::tie(const std::shared_ptr<void> &obj)
{
	tie_ = obj;
	tied_ = true;
}

//当改变Channel所表示的events_事件后 
//update负责在poller里面更改fd对应的事件epoll_ctl
void Channel::update()
{
	//通过Channel所属的EventLoop调用poller方法注册events事件
	loop_->updateChannel(this);
}

//在Channel所属的EventLoop 中 把当下的Channel删除
void Channel::remove()
{
	loop_->removeChannel(this);
}


void Channel::handleEvent(Timestamp receiveTime)
{
	std::shared_ptr<void> guard;
	if(tied_)
	{
		guard = tie_.lock();
		if(guard)
		{
			handleEventWithGuard(receiveTime);
		}
	}	
	else
	{
		handleEventWithGuard(receiveTime);
	}
}

//根据poller通知的channel发生的具体事件
//由channel负责具体调用
void Channel::handleEventWithGuard(Timestamp receiveTime)
{
	LOG_INFO("Channel::handleEventWithGuard revents=%d handleEventWithGuard \n", revents_);	
	LOG_DEBUG("Channel::handleEventWithGuard loop=%p", loop_);
	if((revents_ & POLLHUP) && !(revents_ & POLLIN))
	{
		if(closeCallback_) closeCallback_();
	}
	if(revents_ & (POLLERR | POLLNVAL))
	{
		if(errorCallback_) errorCallback_();
	}
	if(revents_ & (POLLIN | POLLPRI | POLLRDHUP))
	{
		if(readCallback_) readCallback_(receiveTime);
	}
	if(revents_ & POLLOUT)
	{
		if(writeCallback_) writeCallback_();
	}
}
