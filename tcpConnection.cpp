#include "tcpConnection.h"
#include "channel.h"
#include "log.h"
#include "socket.h"
#include "eventLoop.h"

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
		std::placeholders::_1));

	channel_->setWriteCallback(
		std::bind(&TcpConnection::handleWrite, this));

	channel_->setCloseCallback(
		std::bind(&TcpConnection::handleClose, this));

	channel_->setErrorCallback(
		std::bind(&TcpConnection::handleError, this));

	LOG_DEBUG(" TcpConnection::ctor['%s'] at fd='%d' \n",
		name_.c_str(), sockfd);

	socket_->setKeepAlive(true);
}

TcpConnection::~TcpConnection()
{
	LOG_DEBUG("TcpConnection::dtor[%s] at fd=%d state=%d",
		name_.c_str, channel_->fd(), state_.load());
}

void TcpConnection::handleRead(Timestamp receiveTime)
{
	int savedErrno = 0;
	ssize_t n = inputBuffer_.readFd(channel_->fd(), &savedErrno);
	if(n > 0)
	{
		//以建立连接的用户 有可读事件发生了 调用用户传的cb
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
	if(channel_->isWriting())
	{
		int savedErrno = 0;
		ssize_t n = outputBuffer_.writeFd(channel_->fd(), &savedErrno);
		if(n > 0)
		{
			outputBuffer_.retrieve(n);
			if(outputBuffer_.readableBytes() == 0)
			{
				channel_->disableWriting();
				if(writCompleteCallback_)
				{
					loop_->queueInLoop(std::bind(writCompleteCallback_,
						 shared_from_this()));	
				}
				if(state_ == kDisconnecting)
				{
					shutdownInLoop();
				}
				
			}
		}
		else
		{
			 LOG_ERROR("TcpConnection::handleWrite \n");
		}
	}
	else
	{
		LOG_ERROR("TcpConnection::handleWrite Connection fd = %d is down, no more writing \n", 
			channel_->fd());
	}
}

void TcpConnection::handleClose()
{
	LOG_INFO("fd=%d state=%d", channel_->fd(), state_.load());
	setState(kDisconnected);
	channel_->disableAll();
	
	TcpConnectionPtr connPtr(shared_from_this());
	connectionCallback_(connPtr);
	closeCallback_(connPtr);
}

void TcpConnection::handleError()
{
	int err = 0; 
	int optval;
	socklen_t optlen = static_cast<socklen_t>(sizeof(optval));
	
	if(::getsockopt(channel_->fd(), SOL_SOCKET, SO_ERROR, &optval, &optlen) < 0)
	{
		err = errno;
	}
	else
	{
		err = optval;
	}
	LOG_ERROR("TcpConnection::handleError [%s] - SO_ERROR = %d",
                        name_.c_str(), err);
}

