#ifndef COPYABLE
#define COPYABLE

//标签类强调对象是可复制的。
//任何可复制的派生类都应该是值类型。

class Copyable
{
protected:
	Copyable() = default;
	~Copyable() = default;
};


#endif  

