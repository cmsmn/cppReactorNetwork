#ifndef SOCKETS
#define SOCKETS

#include <arpa/inet.h>

namespace Sockets
{

struct sockaddr_in getLocalAddr(int sockfd);

}



#endif
