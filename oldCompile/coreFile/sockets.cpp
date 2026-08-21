#include "sockets.h"
#include "log.h"

#include "strings.h"
struct sockaddr_in Sockets::getLocalAddr(int sockfd)
{
	sockaddr_in localaddr;
	::bzero(&localaddr, sizeof(localaddr));
	socklen_t addrlen = static_cast<socklen_t> (sizeof(localaddr));
	if(::getsockname(sockfd, (sockaddr*)&localaddr, &addrlen) < 0)
	{
		LOG_ERROR("sockets::getLocalAddr");
	}
	return localaddr;
}
