#ifndef STRINGPIECE
#define STRINGPIECE

#include <string>
#include <iosfwd>
#include <cstring>

class StringArg
{
public:
	StringArg(const char* str)
		:str_(str)
	{}

	StringArg(const std::string &str)
		:str_(str.c_str())
	{}

	const char* c_str() const 
	{ return str_; }
		
private:
	const char* str_;

};

class StringPiece
{
private:
	const char* ptr_;
	int length_;

public:
	StringPiece()
		:ptr_ (nullptr)
		,length_(0)
	{}
	StringPiece(const char* str)
		:ptr_(str)
		,length_(static_cast<int>(strlen(ptr_)))
	{}
	StringPiece(const std::string &str)
		:ptr_(str.data())
		,length_(static_cast<int>(str.size()))
	{}
	StringPiece(const char* offset, int len)
		:ptr_(offset)
		,length_(len)
	{}
	
	const char* data() const 
	{ return ptr_; }
	
	int size() const 
	{ return length_; }		



};



#endif

