#include "tcpServer.h"
#include "log.h"
#include "inetAddress.h"
#include "acceptor.h"
#include "eventLoopThreadPool.h"
#include "eventLoop.h"
#include "acceptor.h"
#include "sockets.h"
#include "callbacks.h"




TcpServer::TcpServer(EventLoop *loop, const InetAddress &listenAddr,
			const std::string &nameArg,
			Option option)
	:loop_(CHECK_NOTNULL(loop))
	,ipPort_(listenAddr.toIpPort())
	,name_(nameArg)
	,acceptor_(new Acceptor(loop, listenAddr, option == kReusePort))
	,threadPool_(new EventLoopThreadPool(loop, name_))
	,connectionCallback_(0)
	,messageCallback_(0)
	,started_(0)
	,nextConnId_(1)
{
	//当有新用户连接时调用 newConnection 回调
	acceptor_->setNewConnectionCallback(
		std::bind(&TcpServer::newConnection, 
		this, std::placeholders::_1, 
		std::placeholders::_2)); 
}

TcpServer::~TcpServer()
{
	LOG_FATAL("TcpServer.cpp ~TcpServer [%s] destructing \n", name_.c_str());

	for(auto &item : connections_)
	{
		TcpConnectionPtr conn(item.second);
		item.second.reset();
		conn->getLoop()->runInLoop(
		std::bind(&TcpConnection::connectDestroyed, conn));
	}
}



void TcpServer::setThreadNum(int numThreads)
{
	threadPool_->setThreadNum(numThreads);
}

void TcpServer::start()
{
	if(started_++ == 0) //防止一个TcpServer对象被启动多次
	{
		LOG_TRACE("TcpServer.cpp Start \n");
		threadPool_->start(threadInitCallback_); //启动底层线程池
		loop_->runInLoop(std::bind(&Acceptor::listen, acceptor_.get())); //启动监听
	}	
}

//有一个新的客户端的链接 acceptor会执行这个回调
void TcpServer::newConnection(int sockefd, const InetAddress &peerAddr)
{
	//轮寻算法 选择一个subloop 来管理channel
	EventLoop *ioLoop = threadPool_->getNextLoop();
	char buf[64]={0};
	snprintf(buf, sizeof(buf), "-%s#%d", ipPort_.c_str(), nextConnId_);
	++nextConnId_;
	const std::string connName = name_ + buf;
	LOG_INFO("Tcpserver.cpp newConnection [%s] -new connection [%s] from [%s]",
		name_.c_str(), connName.c_str(), peerAddr.toIpPort().c_str());

	InetAddress localAddr(Sockets::getLocalAddr(sockefd));
	
	if(ioLoop == nullptr)
	{
		LOG_ERROR("TcpServercpp newConnect ionoLoop == nullptr \n");
	}
	
	TcpConnectionPtr conn(new TcpConnection
		(ioLoop, connName, sockefd, localAddr, peerAddr));
	
	connections_[connName] = conn;
	//用户设置的回调
	conn->setConnectionCallback(connectionCallback_);
	conn->setMessageCallback(messageCallback_);
	conn->setWriteCompleteCallback(writeCompleteCallback_);
	//设置如何关闭的回调
	conn->setCloseCallback(
			std::bind(&TcpServer::removeConnection, this, std::placeholders::_1));	
	//直接调用 connectEstablished  
	//使能TcpConnection构造时的handleRead读事件 这样有可读数据就会写到TcpConnection缓冲区
	ioLoop->runInLoop(std::bind(&TcpConnection::connectEstablished,conn));
}

void TcpServer::removeConnection(const TcpConnectionPtr &conn)
{
	loop_->runInLoop(std::bind(&TcpServer::removeConnectionInLoop, this, conn));
}

void TcpServer::removeConnectionInLoop(const TcpConnectionPtr &conn)
{
	LOG_INFO("TcpServer.cpp removeConnectionInLoop [%s] -connection [%s]",
		name_.c_str(), conn->name().c_str());
	
	//从map上删除
	size_t n = connections_.erase(conn->name());
	(void)n;
	EventLoop* ioLoop = conn->getLoop();
	ioLoop->queueInLoop(std::bind(&TcpConnection::connectDestroyed, conn));
}


