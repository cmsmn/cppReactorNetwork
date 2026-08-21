#ifndef INETADDRESS
#define INETADDRESS	


#include <netinet/in.h>
#include <string>

#include "copyable.h"

//cocket地址端口封装类
class InetAddress : Copyable
{
public:
	
	explicit InetAddress(uint16_t port = 0);
	InetAddress(const std::string &ip, uint16_t port);	
	explicit InetAddress(const struct sockaddr_in& addr)
		:addr_(addr)
	{}
	explicit InetAddress(const std::string &ip, sockaddr_in& addr)
		:addr_(addr)
	{}

	
	const struct sockaddr* getSockAddr() const 
	{
		return reinterpret_cast<const struct sockaddr*>(&addr_);
	}; 

	void setSockAddrInet(const struct sockaddr_in &addr){  addr_ = addr; }
	
	std::string toIp() const;
	std::string toIpPort() const;
	uint16_t toPort() const;
	

private:
	struct sockaddr_in addr_;	
};


#endif
