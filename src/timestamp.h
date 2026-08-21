#ifndef TIMESTAMP
#define TIMESTAMP

#include "copyable.h" 

#include <iostream>
#include <string>

//时间类
class Timestamp : public Copyable
{
public:

	static const int kMicroSecondsPerSecond = 1000 * 1000;

	Timestamp()
		:microSecondsSinceEpoch_(0)
	{}

	//explicit 防止函数参数隐式转换
	explicit Timestamp(int64_t microSecondsSinceEpoch)
		:microSecondsSinceEpoch_(microSecondsSinceEpoch)
	{}

	int64_t microSecondsSinceEpoch() const
	{ return microSecondsSinceEpoch_; }

	//微秒时间戳转换秒级Unix时间戳（截断小数，丢弃微秒部分）
	time_t secondsSineceEpoch() const
	{ return microSecondsSinceEpoch_ / kMicroSecondsPerSecond; }

	//返回秒Unix纪元(1970.1.1)到现在的微秒
	static Timestamp now();

	//返回秒.微秒字符串
	std::string toString() const;
	
	//字符串格式时间返回	
	std::string toFormattedString(bool showMicroseconds = true) const;

	//判断时间是否有效
	bool valid() const
	{ return microSecondsSinceEpoch_ > 0 ;}

	//对象交换时间
    void swap(Timestamp& that)
    { std::swap(microSecondsSinceEpoch_, that.microSecondsSinceEpoch_); }
    
	//返回无效时间
    static Timestamp invalid()
    { return Timestamp(); }
    
	//把标准Unix秒转为 muduo 封装的 Timestamp 时间对象，内部统一用微秒存储。
    static Timestamp fromUnixTime(time_t t)
    { return fromUnixTime(t, 0); }
    
	//把标准Unix秒加微秒转为 muduo 封装的 Timestamp 时间对象，内部统一用微秒存储。
    static Timestamp fromUnixTime(time_t t, int microseconds)
    { return Timestamp(static_cast<int64_t>(t) * kMicroSecondsPerSecond + microseconds); }

private:
	//在moduo中所有的计算都用微秒但是在输出时有的会转换成秒
	//用长整型的变量来表示事件
	int64_t microSecondsSinceEpoch_;
};

// inlien 关键字 传统作用：建议编译器把函数内联展开到调用处，消除函数调用开销
// 现代核心作用 C++ 标准规定：所有被inline关键字修饰的函数，在目标文件中都会被标记为 "弱符号"
// 什么是强符号和弱符号？
// 强符号：普通的函数和全局变量都是强符号 一个程序中只能有一个同名的强符号
// 如果有多个，链接器会报 "多重定义" 错误
// 弱符号：inline 函数、模板实例化、未初始化的全局变量都是弱符号 一个程序中可以有多个同名的弱符号
// 链接器会自动选择其中一个作为最终的实现，其他的都会被丢弃
// 完整的工作流程
// 当你在头文件中定义了一个 inline 函数，然后被 100 个.cpp 文件包含：
// 每个.cpp 文件在编译时，都会生成这个 inline 函数的代码
// 每个生成的目标文件中，这个函数都会被标记为弱符号
// 链接的时候，链接器会看到 100 个同名的弱符号
// 链接器会随机选择其中一个作为最终的函数实现
// 其他 99 个都会被直接丢弃，不会出现在最终的可执行文件中
// 而且"直接展开，代码替换，不用调用函数地址" 
// 确实是 inline 解决多重定义的一种情况，但不是唯一情况，更不是根本原因（在上面）


inline bool operator<(Timestamp lhs, Timestamp rhs)
{
	return lhs.microSecondsSinceEpoch() < rhs.microSecondsSinceEpoch();
}

inline bool operator==(Timestamp lhs, Timestamp rhs)
{
	return lhs.microSecondsSinceEpoch() == rhs.microSecondsSinceEpoch();
}

///
/// Gets time difference of two timestamps, result in seconds.
///
/// @param high, low
/// @return (high-low) in seconds
/// @c double has 52-bit precision, enough for one-microsecond
/// resolution for next 100 years.
inline double timeDifference(Timestamp high, Timestamp low)
{
	int64_t diff = high.microSecondsSinceEpoch() - low.microSecondsSinceEpoch();
	return static_cast<double>(diff) / Timestamp::kMicroSecondsPerSecond;
}
///
/// Add @c seconds to given timestamp.
/// 
/// @return timestamp+seconds as Timestamp
///

inline Timestamp addTime(Timestamp timestamp, double seconds)
{
	int64_t dalta = static_cast<int64_t>(seconds * Timestamp::kMicroSecondsPerSecond);
	return Timestamp(timestamp.microSecondsSinceEpoch() + dalta); 
}

#endif
