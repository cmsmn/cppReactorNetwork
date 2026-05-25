#include "socket.h"
#include "inetAddress.h"
#include "log.h"

#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <strings.h>
#include <netinet/tcp.h>




Socket::~Socket()
{
	::close(sockfd_);
}

void Socket::bindAddress(const InetAddress& localaddr)
{
	int ret = ::bind(sockfd_, (sockaddr*)localaddr.getSockAddr(), sizeof(sockaddr_in));
	if(ret < 0)
	{
		LOG_FATAL("Socket::bindAddress fail sockfd=%d \n", sockfd_);
	}
}

void Socket::listen()
{
	int ret = ::listen(sockfd_, SOMAXCONN);
	if(ret < 0)
	{
		LOG_FATAL("Socket::listen fail sockfd=%d \n", sockfd_);
	}
}

int Socket::accept(InetAddress * peeraddr)
{
	struct sockaddr_in addr;
	socklen_t len;
	bzero(&addr, sizeof(sockaddr_in));
	int connfd = ::accept(sockfd_, (struct sockaddr*)&addr, &len);
	if(connfd >= 0)
	{
		peeraddr->setSockAddrInet(addr);
	}
	return connfd;
}

void Socket::shutdownWrite()
{
	if(::shutdown(sockfd_, SHUT_WR) < 0)
	{
		LOG_ERROR("Socket::shutdownWrite \n");
	}
}

void Socket::setTcpNoDelay(bool on)
{
	int optval = on ? 1 : 0;
	::setsockopt(sockfd_, IPPROTO_TCP, TCP_NODELAY, &optval, sizeof(optval));
}

void Socket::setReuseAddr(bool on)
{
	int optval = on ? 1 : 0;
	::setsockopt(sockfd_, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));
}

void Socket::setReusePort(bool on)
{
	int optval = on ? 1 : 0;
	::setsockopt(sockfd_, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval));
}

void Socket::setKeepAlive(bool on)
{
	int optval = on ? 1 : 0;
	::setsockopt(sockfd_, SOL_SOCKET, SO_KEEPALIVE, &optval, sizeof(optval));
}


bool Socket::getTcpInfo(struct tcp_info *tcpi) const
{
	socklen_t len = sizeof(*tcpi);
	
}

bool Socket::getTcpInfoString()
{

}

