#ifndef NONCOPYABLE
#define NONCOPYABLE

/**
*被继承后子类可以正常析构和构造 
*但是无法进行拷贝和赋值操作
*/

class Noncopyable
{
public:
	Noncopyable(const Noncopyable&) = delete;
	Noncopyable& operator=(const Noncopyable&) = delete;
protected:
	//默认实现
	Noncopyable() = default;
	~Noncopyable() = default;
	
};



#endif 
