#ifndef CALLBACKSE
#define CALLBACKSE

#include <memory>
#include <functional>

class Buffer;
class TcpConnection;
class Timestamp;	


using TcpConnectionPtr = 	std::shared_ptr<TcpConnection>;

using TimerCallback = 		std::functional<void()>;

using ConnectionCallback = 	std::function<void (const TcpConnectionPtr&)>;
using CloseCallback = 		std::function<void (const TcpConnectionPtr&)>; 
using WritCompleteCallback = 	std::function<void (const TcpConnectionPtr&)>;
using HighWaterMarkCallback = 	std::function<void (const TcpConnectionPtr&, size_t)>;

using MessageCallback = 	std::function<void (const TcpConnectionPtr&, Buffer*, Timestamp receiveTime)>;



#endif
