#include "tcpConnection.h"
#include "channel.h"
#include "log.h"
#include "socket.h"

#include <errno.h>
#include <functional>

#define OUTPUT_DEBUG

TcpConnection::TcpConnection(EventLoop *loop,
                             const std::string &nameArg,
                             int sockfd,
                             const InetAddress& localAddr,
                             const InetAddress& peerAddr)
	:loop_(CHECK_NOTNULL(loop))
	,name_(nameArg)
	,state_(kConnecting)
	,reading_(true)
	,socket_(new Socket(sockfd))
	,channel_(new Channel(loop, sockfd))
	,localAddr_(localAddr)
	,peerAddr_(peerAddr)
	,highWaterMark_(64*1024*1024)/*64mb*/
{
	//下面给channel设置的回调函数
	//poller给channel通知感兴趣的事件发生
	//channel会执行事件相应的回调函数
	channel_->setReadCallback(
		std::bind(&TcpConnection::handleRead, this, 
		std::placeholdres::_1));

	channel_->setWriteCallback(
		std::bind(&tcpConnection::handleWrite, this));

	channel_->setCloseCallback(
		std::bind(&tcpConnection::handleClose, this));

	channel_->setErrorCallback(
		std::bind(&tcpConnection::handleError, this));

	LOG_DEBUG(" TcpConnection::ctor['%s'] at fd='%d' \n",
		name_.c_str(), sockfd)

	socket_->setKeepAlive(true);
}

TcpConnection::~TcpConnection()
{
	LOG_DEBUG("TcpConnection::dtor[%s] at fd=%d state=%d",
		name_.c_str, channel_->fd(), state_);
}

void TcpConnection::handleRead(Timestamp receiveTime)
{
	int savedErrno = 0;
	ssize_t n = inputBuffer_.readFd(channel_->fd(), &savedErrno);
	if(n > 0)
	{
		messageCallback_(shared_from_this(), &inputBuffer_, receiveTime);
	}
	else if(n == 0)
	{
		handleClose();
	}
	else
	{
		errno = savedErrno;
		LOG_ERROR("TcpConnection::handleRead Errno=%d \n", errno);
		handleError();
	}
}

void TcpConnection::handleWrite()
{
	if(channel_->isReading())
	{
		int savedErrno = 0;
	}
	else
	{
	}
}

void TcpConnection::handleClose()
{

}

void tcpConnection::handleError()
{

}

