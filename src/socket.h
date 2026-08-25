#ifndef MYSOCKET
#define MYSOCKET

#include "timestamp.h"
#include "noncopyable.h"



struct tcp_info;
class InetAddress;

//Socket封装类
class Socket : Noncopyable
{
public:
	explicit Socket(int sockfd)
		: sockfd_(sockfd)
	{}
	~Socket();

	//返回fd
	int fd() const { return sockfd_ ;}
	//绑定
	void bindAddress(const InetAddress& localaddr);
	//监听
	void listen();
	//提取
	int accept(InetAddress * peeraddr);
	//半关闭
	void shutdownWrite();
	
	//设置Nagle算法
	void setTcpNoDelay(bool on);
	//设置地址/端口复用
	void setReuseAddr(bool on);
	//允许多个进程/线程的套接字绑定完全相同的 IP + 端口
	void setReusePort(bool on);
	//TCP层内置的连接保活探测机制
	void setKeepAlive(bool on);
	
	bool getTcpInfo(struct tcp_info*) const;
	bool getTcpInfoString(char* buf, int len) const;


private:
	const int sockfd_;
};




#endif
