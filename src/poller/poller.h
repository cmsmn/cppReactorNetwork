#ifndef POLLER
#define POLLER

#include "noncopyable.h"
#include "timestamp.h"

#include <vector>
#include <unordered_map>	

class Channel;
class EventLoop;

//抽象类
//多路事件分发器的核心io复用模块
class Poller : 	Noncopyable
{
public:
	using ChannelList = std::vector<Channel*>;

	Poller(EventLoop *loop);
	virtual ~Poller();

	// 给所有ip复用保留统一的接口
	// 返回有信号活跃的fd
	virtual Timestamp poll(int timeoutMs, ChannelList *activeChannels) = 0;
	//添加channl到当前loop的poller
	virtual void updateChannel(Channel *channel) = 0;
	//删除
	virtual void removeChannel(Channel *channel) = 0;
	
	//判断参数channel是否在当前Poller中
	bool hasChannel(Channel *channel) const;

	//EventLoop可以通过该接口获取默认的IO复用模式的具体实现
	static Poller* newDefaultPoller(EventLoop *loop);
protected:
	//key是sockfd val是fd所对应的封装的channel
	using ChannelMap = std::unordered_map<int, Channel*>;
	ChannelMap channels_; //当前loop管理的所有的fd封装channel
private:
	EventLoop *ownerLoop_; //定义Poller所属的事件循环EventLoop
};
#endif
