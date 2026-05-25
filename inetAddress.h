#ifndef INETADDRESS
#define INETADDRESS	

#include "noncopyable.h"

#include <netinet/in.h>
#include <string>


class Inetaddress : Noncopyable
{
public:
	
	explicit Inetaddress(uint16_t port);
	Inetaddress(const std::string &ip, uint16_t port);	
	explicit Inetaddress(const std::string &ip, sockaddr_in& addr)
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
