#ifndef EVENTLOOP
#define EVENTLOOP

#include "noncopyable.h"
#include "currentThread.h"
#include "timestamp.h"
#include "timerId.h"
#include "callbacks.h"


#include <functional>
#include <vector>
#include <atomic>
#include <mutex>
#include <memory>

class Channel;
class Poller;
class TimerQueue;

//事件循环类（反应堆） 包含了两大模块 channel事件处理器 poller事件分发器
class EventLoop : Noncopyable
{
public:
	using Functor = std::function<void()>;
	
	EventLoop();
	~EventLoop();

	//开启事件循环
	void loop();
	//退出事件循环
	void quit();

	Timestamp pollReturnTime() const { return pollReturnTime_; }
	
	//在当前loop中执行cb
	void runInLoop(Functor cb);
	//把cb放入队列中 唤醒loop所在的线程 执行cb
	void queueInLoop(Functor cb);	

	//唤醒loop所在的线程
	void wakeup();
	
	//eventloop调用poller方法
	void updateChannel(Channel *channel);
	void removeChannel(Channel *channel);
	bool hasChannel(Channel *channel);
	
	//判断evetloop是否在自己的线程里面
	bool isInloopThread() const { return threadId_ == CurrentThread::tid(); }

	//timers
	TimerId runAt(Timestamp time, TimerCallback cb);
	TimerId runAfter(double delay, TimerCallback cb);
	TimerId runEvery(double interval, TimerCallback cb);
	void cancel(TimerId timerId);
	
private:
	void handleRead();//wake up
	void doPendingFunctors();//执行回调
	
	using ChannelList = std::vector<Channel*>;

	std::atomic<bool> looping_; //原子操作的布尔型 通过CAS实现 事件是否在循环
	std::atomic<bool> quit_; //	标识退出 loop循环
	const pid_t threadId_ ;//当前进程loop所在的线程id

	Timestamp pollReturnTime_; //poller返回的事件channel的时间点
	std::unique_ptr<Poller> poller_; //管理的poller
	
	//作用当mainloop获取一个新用户的channel，
	//通过轮寻算法选择一个subloop
	//通过该成员唤醒subloop处理 channel
	int wakeupFd_;
	//所有的eventloop都会监听wakeupChannel
	//以确保可以让其他的subloop或者mianloop可以跨线程唤醒该线程解除epoll_wait阻塞
	std::unique_ptr<Channel> wakeupChannel_; 

	ChannelList activeChannels_; //
	Channel* currentActiveChannel_; //

	std::atomic<bool> callingPendingFunctors_;//标识当前loop是否有需要执行的回调操作
	std::vector<Functor> pendingFunctors_;//存储loop需要执行的所有回调操作
	std::mutex mutex_;//互斥锁用来保护上面的vector的线程安全操作 

	//timer
	std::unique_ptr<TimerQueue> timerQueue_;//定时器数组
};

#endif
