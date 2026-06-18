#include "httpResponse.h"
#include "buffer.h"

#include <stdio.h>

void HttpResponse::appendToBuffer(Buffer *output) const
{
	//拼接HTTP响应报文
	char buf[32];
	//协议版本 状态码
	snprintf(buf, sizeof(buf), "HTTP/1.1 %d ", statusCode_);
	output->append(buf);
	output->append(statusMessage_);
	output->append("\r\n");
	
	if (closeConnection_)
	{
		//发送完报文关闭连接
		output->append("Connection: close\r\n");
	}
	else
	{
		//包体大小
		snprintf(buf, sizeof(buf), "Content-Length: %zd\r\n", body_.size());
		output->append(buf);
		//发送完保存连接
		output->append("Connection: keep-Alive\r\n");
	}
	
	for(const auto& header : headers_)
	{
		output->append(header.first);
		output->append(": ");
		output->append(header.second);
		output->append("\r\n");
	}
	
	output->append("\r\n");
	output->append(body_);
}
