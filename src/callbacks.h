#ifndef CALLBACKSE
#define CALLBACKSE

#include <memory>
#include <functional>

class Buffer;
class TcpConnection;
class Timestamp;	


using TcpConnectionPtr = 	std::shared_ptr<TcpConnection>;

//定时器回调
using TimerCallback = 		std::function<void()>;

////连接回调
//using ConnectionCallback = 	std::function<void (const TcpConnectionPtr&)>;
////关闭回调
//using CloseCallback = 		std::function<void (const TcpConnectionPtr&)>; 
////写回调
//using WriteCompleteCallback = 	std::function<void (const TcpConnectionPtr&)>;
////高水位回调
//using HighWaterMarkCallback = 	std::function<void (const TcpConnectionPtr&, size_t)>;
////读消息回调
//using MessageCallback = 	std::function<void (const TcpConnectionPtr&, Buffer*, Timestamp receiveTime)>;

using TimerCallback =         std::function<void()>;                  // 定时器超时回调，无参
using ConnectionCallback =    std::function<void(const TcpConnectionPtr&)>; // 连接状态回调：建立/断开时触发
using CloseCallback =         std::function<void(const TcpConnectionPtr&)>; // 连接关闭回调：内部用于清理连接管理表
using WriteCompleteCallback = std::function<void(const TcpConnectionPtr&)>; // 写完成回调：发送缓冲区清空时触发
using HighWaterMarkCallback = std::function<void(const TcpConnectionPtr&, size_t)>; // 高水位回调：发送缓冲区超阈值时触发，参数为当前缓冲区大小
using MessageCallback =       std::function<void(const TcpConnectionPtr&, Buffer*, Timestamp)>; // 消息回调：收到数据时触发，业务核心处理入口



#endif
