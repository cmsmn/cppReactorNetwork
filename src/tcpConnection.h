#ifndef TCPCONNECTION 
#define TCPCONNECTION

#include "noncopyable.h" 
#include "inetAddress.h"
#include "callbacks.h"
#include "buffer.h"
#include "stringPiece.h"

#include <memory>
#include <string>
#include <atomic>
#include <any>


class Channel;
class EventLoop;
class Socket;


//tcpSever -> Acceptor(新用户链接通过accept函数拿到connfd) -> 
//tcpConnection 设置回调-> Channel -> Poller -> Channel的回调操作
//## TcpConnection 的定位
//它是 muduo 网络库分层里的「连接级实体」，职责远不止回调封装：
//资源管理：持有 socket fd、Channel、输入输出 Buffer，管理连接的全部资源生命周期；
//IO 逻辑实现：实现读写事件的具体处理逻辑，处理非阻塞、EAGAIN、粘包缓冲、半关闭等细节；
//状态机管控：用 `state_` 管理连接从建立、半关闭到完全断开的完整流转；
//线程安全封装：提供 `send()` 等对外接口，自动判断线程环境，跨线程自动投递到 IO 线程执行；
//业务交互出口：通过各类回调钩子，把连接生命周期事件和数据事件透传给上层业务。

//tcp回调和状态类
class TcpConnection : Noncopyable
			,public std::enable_shared_from_this<TcpConnection>
{
public:
	TcpConnection(EventLoop *loop, 
		const std::string &name, 
		int sockfd, 
		const InetAddress &localAddr,
		const InetAddress &peerAddr);

	~TcpConnection();

	EventLoop* getLoop() const { return loop_; }
	const std::string& name() const { return name_; }
	const InetAddress& localAddress() const { return localAddr_; }
	const InetAddress& peerAddress() const { return peerAddr_; }

	//判断是否在连接
	bool connected() const { return state_ == kConnected; }
	//判断是否关闭
	bool distributed() const { return state_ == kDisconnected; }

	//发送数据
	void send(const void *message, int len);
	void send(Buffer *message);
	void send(const std::string &buf);
	//关闭链接(半关闭)
	void shutdown();
	
	
	void setConnectionCallback(const ConnectionCallback &cb)
	{ connectionCallback_ = cb; }
	void setMessageCallback(const MessageCallback &cb)
	{ messageCallback_ = cb; }
	void setWriteCompleteCallback(const WriteCompleteCallback &cb)
	{ writeCompleteCallback_ = cb; }
	void setHighWaterMarkCallback(const HighWaterMarkCallback &cb, size_t highWaterMark)
	{ highWaterMarkCallback_ = cb; highWaterMark_ = highWaterMark; }	
	void setCloseCallback(const CloseCallback &cb)
	{ closeCallback_ = cb;}

	Buffer* inputBuffer()
	{ return &inputBuffer_; }
	Buffer outputBuffer()
	{ return outputBuffer_; }
	

	void setContext(const std::any &context)
	{ context_ = context; }
	
	const std::any& getContext() const
	{ return context_; }

	std::any* getMutableContext()
	{ return &context_; }


	//连接建立
	void connectEstablished();
	//连接销毁
	void connectDestroyed();
	

private:
	enum StateE { kDisconnected, kConnecting, kConnected, kDisconnecting };//表示链接的状态

	//读回调
	void handleRead(Timestamp receiveTime);	
	//写回调
	void handleWrite();
	//关闭回调
	void handleClose();
	//错误回调
	void handleError();	
	
	void sendInLoop(const void *data, size_t len);
	void sendInLoop(const StringPiece& message);

	void setState(StateE s){ state_ = s; }

	//调用底层socket封装关闭写
	void shutdownInLoop();


	EventLoop* loop_; //这里不可能是baseloop 因为TcpConnection都是在subloop管理的
	const std::string name_;
	std::atomic<int> state_;
	bool reading_;

	std::unique_ptr<Socket> socket_;
	std::unique_ptr<Channel> channel_;

	const InetAddress localAddr_; //本机地址ip端口
	const InetAddress peerAddr_; //客户端的地址ip端口
	
	ConnectionCallback connectionCallback_;
	MessageCallback messageCallback_;
	WriteCompleteCallback writeCompleteCallback_;
	HighWaterMarkCallback highWaterMarkCallback_;
	CloseCallback closeCallback_;

	size_t highWaterMark_;

	Buffer inputBuffer_; //接受缓冲区
	Buffer outputBuffer_; //发送数据缓冲区
	std::any context_; // boost::any 通用类型容器 通用上下文容器
};
#endif
