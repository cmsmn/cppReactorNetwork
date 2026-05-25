#include "inetAddress.h"
#include "log.h"

#include <strings.h>
#include <cstring>
#include <arpa/inet.h>

InetAddress::InetAddress(uint16_t port) 
{
	bzero(&addr_, sizeof(addr_));
        addr_.sin_family = AF_INET ; 
        addr_.sin_port = htons(port) ;
        addr_.sin_addr.s_addr = htonl(INADDR_ANY) ;
}

InetAddress::InetAddress(const std::string &ip, uint16_t port)
{
	addr_.sin_family = AF_INET ;
	addr_.sin_port = htons(port) ;	
	if(::inet_pton(AF_INET, ip.c_str(), &addr_.sin_addr.s_addr) <= 0)
	{
		LOG_ERROR("error inetaddress.cpp 16 inet_pton ip:%s", ip.c_str());
	}
}

std::string InetAddress::toIp() const
{
	char buf[16] = {0};
	const char* result = ::inet_ntop(AF_INET, &addr_.sin_addr.s_addr, buf, sizeof(buf));
	if(result == nullptr)
	{
		LOG_ERROR("error inetaddress.cpp 26 inet_ntop ");
	}
	return buf;
}

std::string InetAddress::toIpPort() const
{
	char buf[64] = {0};
	const char* result = ::inet_ntop(AF_INET, &addr_.sin_addr.s_addr, buf, sizeof(buf));
        if(result == nullptr)  
        {                      
        	LOG_ERROR("error inetaddress.cpp 37 inet_ntop ");
        }
	size_t end = strlen(buf);
	uint16_t port = ntohs(addr_.sin_port);
	sprintf(buf+end, ":%u", port);
	return buf;
}

uint16_t InetAddress::toPort() const
{
	return ntohs(addr_.sin_port);
}


