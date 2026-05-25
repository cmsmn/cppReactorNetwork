#include "tcpServer.h"
#include "log.h"
#include "inetAddress.h"
#include "acceptor.h"
#include "eventLoopThreadPool.h"
#include "eventLoop.h"
#include "acceptor.h"

TcpServer::TcpServer(EventLoop *loop, const InetAddress &listenAddr,
			const std::string &nameArg,
			Option option)
	:loop_(CHECK_NOTNULL(loop))
	,ipPort_(listenAddr.toIpPort())
	,name_(nameArg)
	,acceptor_(new Acceptor(loop, listenAddr, option == kReusePort))
	,threadPool_(new EventLoopThreadPool(loop, name_))
	,connectionCallback_()
	,messageCallback_(0)
	,nextConnId_(1)
{
	//当有新用户连接时调用 newConnection 回调
	acceptor_->setNewConnectionCallback(
		std::bind(&TcpServer::newConnection, 
		this, std::placeholders::_1, 
		std::placeholders::_2)); 
}


void TcpServer::setThreadNum(int numThreads)
{
	threadPool_->setThreadNum(numThreads);
}

void TcpServer::start()
{
	if(started_++ == 0) //防止一个TcpServer对象被启动多次
	{
		threadPool_->start(threadInitCallback_);
		loop_->runInLoop(std::bind(&Acceptor::listen, acceptor_.get()));
	}	
}


void TcpServer::newConnection(int sockefd, const InetAddress &peerAddr)
{
	//EventLoop *ioLoop = threadPool_->getNextLoop();
	//char buf[64];
	//snprintf(buf, sizeof(buf), "-%s#%d", ipPort_.c_str(), nextConnId_);
	//++nextConnId_;

	//InetAddress localAddr()
}
