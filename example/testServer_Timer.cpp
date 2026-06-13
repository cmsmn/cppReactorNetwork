#include "tcpServer.h"
#include "log.h"
#include "callbacks.h"
#include "timestamp.h"
#include "eventLoop.h"

#include <string>
#include <functional>

class EchoServer
{
public:
	EchoServer(EventLoop *loop, const InetAddress &addr, std::string name)
		:server_(loop, addr, name)
		,baseloop_(loop)
	{
		
		server_.setConnectionCallback(
			std::bind(&EchoServer::onConnection, 
			this,
			std::placeholders::_1));
	
		server_.setMessageCallback(
			std::bind(&EchoServer::onMessage,
			this, 
			std::placeholders::_1,
			std::placeholders::_2,
			std::placeholders::_3));
		server_.setThreadNum(2);
	}

	void start()
	{
		server_.start();
	}
private:
	
	void onConnection(const TcpConnectionPtr &conn)
	{
		if(conn->connected())
		{
			LOG_INFO("conn UP : [%s -> %s]  state:online \n",
			conn->peerAddress().toIpPort().c_str(),
			conn->localAddress().toIpPort().c_str());
		}
		else
		{
			LOG_INFO("conn UP : [%s -> %s]  state:offline \n",
                        conn->peerAddress().toIpPort().c_str(),
                        conn->localAddress().toIpPort().c_str());
  
		}
	}

	void onMessage(const TcpConnectionPtr &conn,
			Buffer *buffer, Timestamp time)
	{
		std::string buf = buffer->retrieveAllAsString();
		conn->send(buf);
		//conn->shutdown();
	}

	EventLoop *baseloop_;
	TcpServer server_;

};


int main()
{	
	EventLoop loop;
	InetAddress addr(4321);
	EchoServer server(&loop, addr, "test01");
	loop.runEvery(5.0, []{printf("[Timer] this 5s %s \n", Timestamp::now().toString().c_str());});
	loop.runEvery(10.0, []{printf("[Timer] this 10s %s \n", Timestamp::now().toString().c_str());});
	server.start();
	loop.loop();

	
	return 0;
}
