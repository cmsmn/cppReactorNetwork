#ifndef THREAD
#define THREAD

#include "noncopyable.h"

#include <functional>
#include <thread>
#include <memory>
#include <unistd.h>
#include <string>
#include <atomic>

//线程类
class Thread : Noncopyable
{
public: 
	using ThreadFunc = std::function<void()>;
	
	explicit Thread(ThreadFunc, const std::string &name = std::string());
	~Thread();

	//开启线程
	void start();
	
	void join();
	
	//线程是否在运行
	bool started() const { return started_; };
	//返回线程id
	pid_t tid() const { return tid_; };
	//返回名字
	const std::string &name() const  { return name_; };

	//返回创建多少线程
	static int32_t numCreated() { return numCreated_; };
	
private:
	//设置线程默认名称
	void setDefaultName();
	
	bool started_; //线程是否在运行
	bool joined_; 
	std::shared_ptr<std::thread> thread_; //线程指针
	pid_t tid_; //线程id
	ThreadFunc func_; //线程执行的任务函数
	std::string name_; 
	static std::atomic<int32_t> numCreated_;//记录线程创建的数量
};


#endif 
