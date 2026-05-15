#ifndef TIMESTAMP
#define TIMESTAMP
 
#include <iostream>
#include <string>

class Timestamp
{
public:

	Timestamp();

	explicit Timestamp(int64_t microSecondsSinceEpoch);

	//返回秒
	static Timestamp now();

	//返回字符串秒
	std::string toString() const;
	
	//字符串格式时间返回	
	std::string toFormattedString(bool showMicroseconds) const;

	static const int kMicroSecondsPerSecond = 1000 * 1000;
private:
	int64_t microSecondsSinceEpoch_;
};
#endif
