#include "tcpServer.h"
#include "log.h"
#include "timestamp.h"
#include "eventLoop.h"

#include <functional>
#include <string>
#include <iostream>
class ChatServer
{
public:
    //3 明确 TcpServer 需要什么构造函数 输出ChatServer的参数
    ChatServer(EventLoop *loop,  //事件循环
        const InetAddress &addr,  //IP地址加端口
        const std::string &name) // 服务器名字
        :server_(loop, addr, name)
        ,baseloop_(loop)
    {
        //设置连接回调函数
        server_.setConnectionCallback(        
            std::bind(&ChatServer::onConnection
            , this
            , std::placeholders::_1));

        //设置事件处理回调函数
        server_.setMessageCallback(
            std::bind(&ChatServer::onMessage
            , this
            , std::placeholders::_1
            , std::placeholders::_2
            , std::placeholders::_3));  

        //5 设置服务器端的线程数量
        server_.setThreadNum(3);
    }

    //开启事件循环
    void start()
    {
        server_.start();        
    }


private:
    //4 在当前服务器类的构造函数当中 注册处理连接的回调函数 处理事件的回调函数

    //用户的连接创立和断开的回调
    void onConnection(const TcpConnectionPtr &conn)
    {
        if(conn->connected())
	{
		LOG_INFO("class EchoServer conn UP : [%s -> %s]  state:online \n",			
		conn->peerAddress().toIpPort().c_str(),
		conn->localAddress().toIpPort().c_str());
	}
	else
	{
		LOG_INFO("---class EchoServer conn UP : [%s -> %s]  state:offline \n",
           	conn->peerAddress().toIpPort().c_str(),
           	conn->localAddress().toIpPort().c_str());
           	conn->shutdown(); //半关闭 数据全部读完 close(fd)
	}
    }

    //专门处理用户的读写事件
    void onMessage(const TcpConnectionPtr &conn //连接
        , Buffer *buffer //缓冲区
        , Timestamp time) //接收到数据的时间戳
    {
        std::string retBuf = buffer->retrieveAllAsString();
        std::cout<<"recv data " << retBuf << " time " << time.toString() << std::endl;
        conn->send(retBuf);
    }

    TcpServer server_; //1 组合 TcpServer 对象
    EventLoop *baseloop_; //2 创建 EventLoop 事件循环对象
};

int main()
{
    EventLoop loop;
	InetAddress addr(2222);
	ChatServer server(&loop, addr, "test01");
	server.start();//开启服务器
	loop.loop();//epoll_wait 以堵塞方式等待新用户连接 已连接用户等读写事件
	LOG_ERROR("------------------------------------------------------------\n");
	return 0;
}
