#ifndef ACCEPTOR
#define ACCEPTOR

#include "noncopyable.h"
#include "channel.h"
#include "socket.h"

#include <functional>

class EventLoop;
class InetAddress;


class Acceptor :Noncopyable
{
public:

	using NewConnectionCallback = std::function<void (int sockfd, const InetAddress&)>;

	Acceptor(EventLoop *loop, const InetAddress &listenAddr, bool reuseport);
	~Acceptor();

	void setNewConnectionCallback(const NewConnectionCallback &cb){ newConnectionCallback_ = std::move(cb); }
	//启动监听
	void listen();
	//返回是否在监听
	bool listening() const { return listening_; }
	

private:
	void handleRead();

	EventLoop *loop_;//Acceptor 用的是用的是用户定义的baseloop 也叫做 mainloop
	Socket acceptSocket_; //提取的套价值
	Channel acceptChannel_; //提取的套接字封装的Channel
	NewConnectionCallback newConnectionCallback_; //
	bool listening_;
	int idleFd_;



};


#endif
