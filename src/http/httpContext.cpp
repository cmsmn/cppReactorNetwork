#include "buffer.h"
#include "httpContext.h"
#include "httpRequest.h"
#include "log.h"

#include <assert.h>

//不定 不定 定
//GET /路/径/xcgiwq/a.txt HTTP/1.0\r\n
//处理请求行
bool HttpContext::processRequestLine(const char *begin, const char *end)
{
	bool succeed = false;
	const char *start = begin;
	//std::find左闭右开 找到返回当前元素指针或者迭代器 没有返回\0或者末尾迭代器
	//获取方法串	
	const char *space = std::find(start, end, ' ');
	if(space != end && request_.setMethod(start, space))
	{
		//获取路径串
		start = space + 1;
		space = std::find(start, end, ' ');
		if(space != end)
		{
			const char * question = std::find(start, space, '?');
			if(question != space)
			{
				//有查询串
				request_.setPath(start, question);
				request_.setQuery(question, space);
			}
			else
			{
				//纯路径
				request_.setPath(start,space);
			}
			//获取协议串
			start = space + 1;
			//HTTP/1.1 HTTP/2.0 == len8
			succeed = (end - start == 8) && (std::equal(start, end-1, "HTTP/1."));
			assert(succeed);
			if(succeed)
			{
				LOG_DEBUG("show end-1 is %c \n",*(end-1));
				if(*(end - 1) == '1')
				{
					request_.setVersion(HttpRequest::kHttp11);			
				}
				else if(*(end - 1) == '0')
				{
					request_.setVersion(HttpRequest::kHttp10);
				}
				else
				{
					succeed = false;	
				}
			}				
		}
	}
	else
	{
		LOG_DEBUG("HttpContext.CPP false <space!=end&&request_.setMethod(start, space)> \n");
	}
	return succeed;
}

bool HttpContext::parseRequest(Buffer *buf, Timestamp receiveTime)
{
	//const std::string ret = buf->getReadAllBufferDataToString();     
	//LOG_DEBUG("HttpContext.cpp recv raw data \n%s", ret.c_str());

	bool ok = true;
	bool hasMore = true;
	while(hasMore)
	{
		if(state_  == kExpectRequestLine)
		{
			const char *crlf = buf->findCRLF();
			if(crlf)
			{
				ok = processRequestLine(buf->peek(), crlf);
				if(ok)
				{
					LOG_DEBUG("HttpContext.CPP true OK \n");
					request_.setReceiveTime(receiveTime);
					buf->retrieveUntil(crlf + 2);
					state_ = kExpectHeaders;
				}
				else
				{
					LOG_DEBUG("HttpContext.CPP false OK \n");
					hasMore = false;
				}
			}
			else
			{
				LOG_DEBUG("HttpContext.CPP false crlf \n");
				hasMore = false;
			}
		}
		else if(state_ == kExpectHeaders)
		{
			 LOG_DEBUG("HttpContext.CPP true state_ == kExpectHeaders \n");
			const char *crlf = buf->findCRLF();
			if(crlf)
			{
				const char *colon = std::find(buf->peek(), crlf, ':');
				if(colon != crlf)
				{
					request_.addHeader(buf->peek(), colon, crlf);
				}
				else
				{
					state_ = kGotAll;
					hasMore = false;
				}
				buf->retrieveUntil(crlf + 2);
			}
			else
			{
				LOG_DEBUG("HttpContext.CPP false state_ == kExpectHeaders \n");
				hasMore = false;
			}
		}
		else if(state_ == kExpectBody)
		{
		
		}
	}
	return ok;
}
