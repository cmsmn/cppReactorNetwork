#include "acceptor.h"
#include "log.h"
#include "inetAddress.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>


static int createNonbloocking()
{
	int sockfd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
	if(sockfd < 0)
	{
		LOG_FATAL("Acceptorcpp::createNonbloocking fatal\n");
	}
	return sockfd;
}


Acceptor::Acceptor(EventLoop *loop, const InetAddress &listenAddr, bool reuseport)
	:loop_(loop)
	,acceptSocket_(createNonbloocking())
	,acceptChannel_(loop, acceptSocket_.fd())
	,listening_(false)
{
	acceptSocket_.setReuseAddr(true);
	acceptSocket_.setReusePort(reuseport);
	acceptSocket_.bindAddress(listenAddr);
	//有新的链接要执行这一个回调将cfd封装成channel然后唤醒subloop将封装的cfd传给sub
	acceptChannel_.setReadCallback(std::bind(&Acceptor::handleRead, this));
}

Acceptor::~Acceptor()
{
	acceptChannel_.disableAll();
	acceptChannel_.remove();
}


void Acceptor::listen()
{
	listening_ = true;
	acceptSocket_.listen();
	acceptChannel_.enableReading();//启用读事件关注
}

void Acceptor::handleRead()
{
	InetAddress peerAddr;
	int connfd = acceptSocket_.accept(&peerAddr);
	if(connfd >= 0)
	{
		if(newConnectionCallback_)
		{
			//轮寻找到subloop唤醒分发cfd封装channel
			newConnectionCallback_(connfd, peerAddr); 
		}
		else
		{
			::close(connfd);
		}
	}
	else
	{
		LOG_ERROR("Acceptor::handleRead \n");
			
		if(errno == EMFILE)
		{
			LOG_ERROR("Acceptor::handleRead 文件描述符满了 \n");
		}
	}
}
