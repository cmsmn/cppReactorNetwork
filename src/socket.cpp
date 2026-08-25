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
	socklen_t len = sizeof(addr);
	bzero(&addr, sizeof(sockaddr_in));
	int connfd = ::accept4(sockfd_, (struct sockaddr*)&addr, &len,
				SOCK_NONBLOCK | SOCK_CLOEXEC);
	if(connfd >= 0)
	{
		peeraddr->setSockAddrInet(addr);
	}
	return connfd;
}

void Socket::shutdownWrite()
{
	//关闭socket写端、发起TCP半关闭 
	if(::shutdown(sockfd_, SHUT_WR) < 0)
	{
		LOG_ERROR("Socket::shutdownWrite\n");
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
	bzero(tcpi, len);
	return ::getsockopt(sockfd_, SOL_TCP, TCP_INFO, tcpi, &len) == 0;
}

bool Socket::getTcpInfoString(char *buf, int len) const
{
	struct tcp_info tcpi;
	bool ok =getTcpInfo(&tcpi);
	if(ok)
	{
		snprintf(buf, len, "unrecovered=%u "
		"rto=%u ato=%u snd_mss=%u rcv_mss=%u "
		"lost=%u retrans=%u rtt=%u rttvar=%u "
		"sshthresh=%u cwnd=%u total_retrans=%u",
             	tcpi.tcpi_retransmits,  // Number of unrecovered [RTO] timeouts
             	tcpi.tcpi_rto,          // Retransmit timeout in usec
             	tcpi.tcpi_ato,          // Predicted tick of soft clock in usec
             	tcpi.tcpi_snd_mss,
             	tcpi.tcpi_rcv_mss,
             	tcpi.tcpi_lost,         // Lost packets
             	tcpi.tcpi_retrans,      // Retransmitted packets out
             	tcpi.tcpi_rtt,          // Smoothed round trip time in usec
             	tcpi.tcpi_rttvar,       // Medium deviation
            	tcpi.tcpi_snd_ssthresh,
            	tcpi.tcpi_snd_cwnd,
            	tcpi.tcpi_total_retrans);  
	}
	return ok;
}

