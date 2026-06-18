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
	static const size_t kCheapPrepend = 8;
	static const size_t kInitialSize = 2048;
	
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

  	char* beginWrite()
  	{ return begin() + writerIndex_; }

  	const char* beginWrite() const
  	{ return begin() + writerIndex_; }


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

	void retrieveAll()
 	{
    		readerIndex_ = kCheapPrepend;
    		writerIndex_ = kCheapPrepend;
  	}

	std::string retrieveAllAsString()
  	{
    		return retrieveAsString(readableBytes());
  	}

  	std::string retrieveAsString(size_t len)
  	{
    		std::string result(peek(), len);
    		retrieve(len);
    		return result;
  	}

	//#ifdef DEBUG
	const std::string getReadAllBufferDataToString() const
	{
		std::string result(peek(), readableBytes());
		return result;
	}
	
	//#eddndif
	
	void ensureWritableBytes(size_t len)
 	{
    		if (writableBytes() < len)
    		{
      			makeSpace(len);
    		}
  	}
	
	void append(const StringPiece &str)
	{
		append(str.data(), str.size());
	}	
	
	void append(const char* /*restrict*/ data, size_t len) //将数据添加到缓冲区
  	{
    		ensureWritableBytes(len);
    		std::copy(data, data+len, beginWrite());
  	  	hasWritten(len);
  	}

	void hasWritten(size_t len)
  	{
    		writerIndex_ += len;
  	}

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

	void retrieveUntil(const char *end)
	{
		retrieve(end - peek());
	}


	ssize_t readFd(int fd, int* savedErrno);

	ssize_t writeFd(int fd, int* savedErrno);
private:

	char* begin() //返回数组首地址指针
	{ return &*buffer_.begin(); }
	const char* begin() const
	{ return &*buffer_.begin(); }

	void makeSpace(size_t len)//扩容
  	{
   	 	if (writableBytes() + prependableBytes() < len + kCheapPrepend)
    		{	
			//如果数组没用空间容纳就扩容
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

	std::vector<char> buffer_;
	size_t readerIndex_;
	size_t writerIndex_;

	static const char kCRLF[];
};



#endif

