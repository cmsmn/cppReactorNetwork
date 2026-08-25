#ifndef BUFFER
#define BUFFER

#include "stringPiece.h"

#include <vector>
#include <string>
#include <string.h>
#include <algorithm>



class Buffer 
{
public:
	static const size_t kCheapPrepend = 8; //预留头的长度
	static const size_t kInitialSize = 2048; //缓冲区大小
	
	explicit Buffer(size_t initialSize = kInitialSize)
		:buffer_(kCheapPrepend + initialSize)
		,readerIndex_(kCheapPrepend)
		,writerIndex_(kCheapPrepend)
	{}

	size_t readableBytes() const //可读的长度
	{ return writerIndex_ - readerIndex_; }

	size_t writableBytes() const //可写的长度
	{ return buffer_.size() - writerIndex_; }

	size_t prependableBytes() const //返回头长度
	{ return readerIndex_; }

	const char* peek() const //返回可读的数据的起点位置
	{ return begin() + readerIndex_; }

  	char* beginWrite() //返回可写的起点位置
  	{ return begin() + writerIndex_; }

  	const char* beginWrite() const //返回可写的起点位置
  	{ return begin() + writerIndex_; }

	//去除读取的数据长度
	void retrieve(size_t len)
  	{
   		if (len < readableBytes())
   		{
   		readerIndex_ += len;
   		}
   		else
   		{
   		retrieveAll();
   		}
  	}	

	//全读完复位
	void retrieveAll()
 	{
    		readerIndex_ = kCheapPrepend;
    		writerIndex_ = kCheapPrepend;
  	}


	std::string retrieveAllAsString()
  	{
    		return retrieveAsString(readableBytes());
  	}

	//把onMessage函数上报的buff数据转换成string类型的数据返回
  	std::string retrieveAsString(size_t len)
  	{
    		std::string result(peek(), len);
    		retrieve(len);
    		return result;
  	}

	#ifdef DEBUG
	const std::string getReadAllBufferDataToString() const
	{
		std::string result(peek(), readableBytes());
		return result;
	}
	#endif
	
	//判断写入空间够不够
	void ensureWritableBytes(size_t len)
 	{
    		if (writableBytes() < len)
    		{
      			makeSpace(len); //扩容函数
			}
  	}
	
	void append(const StringPiece &str)//将字符串数据添加到缓冲区
	{
		append(str.data(), str.size());
	}	
	
	void append(const char* /*restrict*/ data, size_t len) //将数据添加到缓冲区
  	{
    	ensureWritableBytes(len);
    	std::copy(data, data+len, beginWrite());
  	  	hasWritten(len);
  	}

	//写入更新
	void hasWritten(size_t len)
  	{
    	writerIndex_ += len;
  	}

	void retrieveUntil(const char *end)
	{
		retrieve(end - peek());
	}

	//从fd里读取数据
	ssize_t readFd(int fd, int* savedErrno);
	
	ssize_t writeFd(int fd, int* savedErrno);

	//HTTP请求头解析工具
	const char* findCRLF() const
	{
		const char *crlf = std::search(peek(), beginWrite(), kCRLF, kCRLF+2);
		return crlf == beginWrite() ? nullptr : crlf ;
	}
	const char* findCRLFOptimize() const
	{
		const char *crlf = static_cast<const char*>
			(memmem(peek(), readableBytes(), kCRLF, 2));
		return crlf == beginWrite() ? nullptr : crlf ;
	}

private:

	char* begin() //返回数组首地址指针
	{ return &*buffer_.begin(); }
	const char* begin() const
	{ return &*buffer_.begin(); }

	void makeSpace(size_t len)//扩容
  	{
   	 	if (writableBytes() + prependableBytes() < len + kCheapPrepend)
    		{	
				//如果数组没有空间容纳就扩容
      			buffer_.resize(writerIndex_+len);
    		}	
    		else
    		{
			//如果有空间向前压缩
      			size_t readable = readableBytes();
      			std::copy(begin()+readerIndex_,
                		begin()+writerIndex_,
                		begin()+kCheapPrepend);
      			readerIndex_ = kCheapPrepend;
      			writerIndex_ = readerIndex_ + readable;
    		}
  	}		

	std::vector<char> buffer_; //缓冲区数组
	size_t readerIndex_; //数据可读的下标
	size_t writerIndex_; //数据可写的下标

	static const char kCRLF[];
};



#endif

