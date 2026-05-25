#ifndef MYSOCKET
#define MYSOCKET

#include "timestamp.h"
#include "noncopyable.h"



struct tcp_info;
class InetAddress;

class Socket : Noncopyable
{
public:
	explicit Socket(int sockfd)
		: sockfd_(sockfd)
	{}
	~Socket();;
	
	int fd() const { return sockfd_ ;}
	void bindAddress(const InetAddress& localaddr);
	void listen();
	int accept(InetAddress * peeraddr);
	
	void shutdownWrite();
	
	void setTcpNoDelay(bool on);
	void setReuseAddr(bool on);
	void setReusePort(bool on);
	void setKeepAlive(bool on);
	
	bool getTcpInfo(struct tcp_info*) const;
	bool getTcpInfoString(char* buf, int len) const;


private:
	const int sockfd_;
};




#endif
