#ifndef TCPSERVER
#define TCPSERVER

#include "noncopyable.h"
#include "tcpConnection.h"
#include "callbacks.h"


#include <functional>
#include <string>
#include <memory>
#include <atomic>
#include <unordered_map>

class Acceptor;
class EventLoop;
class EventLoopThreadPool;
class InetAddress;


class TcpServer : Noncopyable
{
public:
	//loop线程初始化回调
	using ThreadInitCallback = std::function<void(EventLoop*)>;

	enum Option
	{
		//不复用端口
		kNoReusePort,
		//复用端口
		kReusePort,
	};
	 
	TcpServer(EventLoop *loop, 
		const InetAddress &listenAddr, 
		const std::string &nameArg,
		Option option = kReusePort);
	~TcpServer();

	const std::string& ipPort() const { return ipPort_; }
	const std::string& name() const { return name_; }
	EventLoop* getLoop() const { return loop_; }

	//设置底层subloop的个数
    void setThreadNum(int numThreads);

	//设置线程初始化触发回调
	void setThreadInitCallback(const ThreadInitCallback &cb)
	{ threadInitCallback_ = cb; }
	//设置连接建立和连接断开回调
	void setConnectionCallback(const ConnectionCallback &cb)
	{ connectionCallback_ = cb; }
	//设置消息读写事件回调
	void setMessageCallback(const MessageCallback &cb)
	{ messageCallback_ = cb; }
	//数据发送完成回调
	void setWriteCompleteCallback(const WriteCompleteCallback &cb)
	{ writeCompleteCallback_ = cb; }

	std::shared_ptr<EventLoopThreadPool> threaPool()
	{ return threadPool_; }
	
	//开启服务器监听
	void start();	
	
private:
	//将新用户的连接传给tcpConnection封装管理
	//有一个新的客户端的链接 acceptor会执行这个回调
	void newConnection(int sockfd, const InetAddress &peerAddr);
	//删除tcpConnectionfd对象
	void removeConnection(const TcpConnectionPtr &conn);
	void removeConnectionInLoop(const TcpConnectionPtr &conn);
	
	EventLoop *loop_; // the acceptor loop(mainloop baseloop)
	const std::string ipPort_;
	const std::string name_;

	std::unique_ptr<Acceptor> acceptor_; //运行在 mainloop任务负责监听新事件
	std::shared_ptr<EventLoopThreadPool> threadPool_; //one lop per thread
	
	ConnectionCallback connectionCallback_; //新链接时的回调
	MessageCallback messageCallback_; //有读写消息的回调
	WriteCompleteCallback writeCompleteCallback_; //消息发完成的以后的回调
	
	ThreadInitCallback threadInitCallback_;// loop线程初始化的回调
	std::atomic_int started_;
	
	int nextConnId_;

	using ConnectionMap = std::unordered_map<std::string, TcpConnectionPtr>;
	ConnectionMap connections_;//保存所有的链接
};
#endif
