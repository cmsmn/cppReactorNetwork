#include "tcpConnection.h"
#include "channel.h"
#include "log.h"
#include "socket.h"
#include "eventLoop.h"

#include <errno.h>
#include <functional>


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

	LOG_DEBUG("TcpConnection::TcpConnection ctor[%s] at fd=%d \n",
		name_.c_str(), sockfd);

	socket_->setKeepAlive(true);
}

TcpConnection::~TcpConnection()
{
	LOG_DEBUG("TcpConnection::~TcpConnection dtor[%s] at fd=%d state=%d",
		name_.c_str(), channel_->fd(), state_.load());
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
				if(writeCompleteCallback_)
				{
					//数据发送完触发用户设置的回调
					loop_->queueInLoop(std::bind(writeCompleteCallback_,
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
		LOG_ERROR("TcpConnection::handleWrite Connection fd=%d is down, no more writing \n", 
			channel_->fd());
	}
}

void TcpConnection::handleClose()
{
	LOG_INFO("TcpConnection::handleClose fd=%d state=%d", channel_->fd(), state_.load());
	setState(kDisconnected);
	channel_->disableAll();
	
	TcpConnectionPtr connPtr(shared_from_this());
	connectionCallback_(connPtr); //执行连接关闭的回调
	closeCallback_(connPtr); //执行关闭的回调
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
	LOG_ERROR("TcpConnection::handleError [%s] SO_ERROR=%d",
                        name_.c_str(), err);
}

void TcpConnection::send(const std::string &buf)
{
	//异步操作必须保证在执行时数据仍然有效，而最常用、最安全的方式就是让异步任务持有数据的独立副本（或通过移动转移所有权）
	if(state_ == kConnected)
	{
		if(loop_->isInloopThread())
		{
			sendInLoop(buf.c_str(), buf.size());
		}
		else
		{
			// 仅绑定外部指针，生命周期依赖外部对象，异步后可能悬空。
			// LOG_DEBUG("TcpConnection.cpp Not my own thread sand\n");
			// void (TcpConnection::*fp)(const void *data, size_t len) 
			// 	= &TcpConnection::sendInLoop;
			// loop_->runInLoop(std::bind(fp,
			// 			shared_from_this(),
			// 			buf.c_str(),
			// 			buf.size()));
		
			//深拷贝并通过 lambda 捕获，生命周期由闭包管理，异步后安全。
			TcpConnectionPtr guard = shared_from_this();   // 保证对象存活
    		std::string copy(buf);                         // 深拷贝数据
    		loop_->runInLoop(
				[guard, copy]() 
				{
    		    guard->sendInLoop(copy.data(), copy.size());
    			}
			);
		}
	}
}

void TcpConnection::send(Buffer *buf)
{
	if(state_ == kConnected)
	{
		if(loop_->isInloopThread())
		{
			sendInLoop(buf->peek(), buf->readableBytes());
			buf->retrieveAll();
		}
		else
		{
			void (TcpConnection::*fp)(const StringPiece &message) 
				= &TcpConnection::sendInLoop;
			loop_->runInLoop(std::bind(fp, 
						shared_from_this(), 
						buf->retrieveAllAsString()));
			
		}
	}
}

void TcpConnection::sendInLoop(const StringPiece &message)
{
	sendInLoop(message.data(), message.size());
}

//发送数据 应用层写的块 但是内核发送数据慢 需要把发送数据写到缓冲区
//而且还要设置水位回调
void TcpConnection::sendInLoop(const void *data, size_t len)
{
	ssize_t nwrote = 0;
	size_t remaining = len; //没有发送完的数据
	bool faultError = false;
	
	//之前调用过connection的shutdownWrite 不能在发送了
	if(state_ == kDisconnected)
	{
		LOG_ERROR("TcpConnection::sendInLoop disconnected, give up writing \n");
		return;
	}
	
	//表示channel_第一次写数据而且缓冲区没用可读数据（就是待发送数据）
	if(!channel_->isWriting() && outputBuffer_.readableBytes() == 0)
	{
		nwrote = ::write(channel_->fd(), data, len);
		if(nwrote >= 0)
		{
			remaining = len - nwrote;
			if(remaining == 0 && writeCompleteCallback_)
			{
				//一次性就把数据全部完成了 所以就不用注册channel写事件监听
				//直接调用回调就好了
				//必须用queueInLoop异步调用，不能直接调用
				//直接调用会导致用户在回调中send时发生无限递归栈溢出
				loop_->queueInLoop(std::bind(writeCompleteCallback_, shared_from_this()));
			}
		}
		else // < 0
		{
			nwrote = 0;
			if(errno != EWOULDBLOCK)//非堵塞没用数据的错误
			{
				LOG_ERROR("TcpConnection::sendInLoop\n");
				if(errno == EPIPE || errno == ECONNRESET)
				{
					faultError = true;
				}
			}
		}
	}
	//说明这次write 并没有把数据全部发送出去
	//说明这次数据需要保存到缓冲区中下次在发
	//还得注册channel的epollout事件 
	//poller发现tcp的发送缓冲区有空间
	//通知sock-channel 监听的读事件发送 调用handleWrite回调
	if(!faultError && remaining >0) 
	{
		size_t oldLen = outputBuffer_.readableBytes();
		if(oldLen + remaining >= highWaterMark_ 
			&& oldLen < highWaterMark_
			&& highWaterMarkCallback_)
		{	
			//超过水位线调用水位回调
			loop_->queueInLoop(std::bind(highWaterMarkCallback_, 
			shared_from_this(),
			oldLen + remaining));
		}
		
		//将未发送完的数据添加到缓冲区
		outputBuffer_.append(static_cast<const char*>(data) + nwrote, remaining);
		if(!channel_->isWriting())
		{
			channel_->enableWriting();
		}
	}
}

void TcpConnection::connectEstablished()
{
	setState(kConnected);
	channel_->tie(shared_from_this());
	channel_->enableReading(); //向poller注册channel的读事件（epollin）  
	//新链接建立执行回调 
	connectionCallback_(shared_from_this());	
}

void TcpConnection::connectDestroyed()
{
	if(state_ == kConnected)
	{
		setState(kDisconnected);
		channel_->disableAll();
	
		connectionCallback_(shared_from_this());
	}
	channel_->remove();
}

void TcpConnection::shutdown()
{
	if(state_ == kConnected)
	{
		setState(kDisconnecting);
		loop_->runInLoop(std::bind(&TcpConnection::shutdownInLoop, this));
	}
}

void TcpConnection::shutdownInLoop()
{
	//没有关注写事件就代表发送缓冲区的数据都完成了代表可以正常关闭
	if(!channel_->isWriting())
	{
		socket_->shutdownWrite();
	}

}

