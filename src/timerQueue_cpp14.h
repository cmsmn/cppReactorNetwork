#ifndef TIMERQUEUE
#define TIMERQUEUE

#include "timestamp.h"
#include "callbacks.h"
#include "channel.h"

#include <set>
#include <vector>

class EventLoop;
class Timer;
class TimerId;

class TimerQueue : Noncopyable
{
public:
private:
	// FIXME: use unique_ptr<Timer> instead of raw pointers.
	// This requires heterogeneous comparison lookup (N3465) from C++14
	// so that we can find an T* in a set<unique_ptr<T>>.

	// 因为cpp11的设计中 std::set.find 只支持完全相同的类型
	// 对于std::set<std::unique_ptr<Timer>>来说，
	// key_type就是std::unique_ptr<Timer>。
	// 这意味着你只能传一个std::unique_ptr<Timer>给find()，而不能传一个Timer*。
	
	//但是cpp14(N3456)方案解决这个问题支持异构比较查找(如果忘了详细看笔记去)
	//所以接下俩我用cpp14的标准重构一下也可能会写 cpp11 cpp14 两个版本的
	
}


#endif
