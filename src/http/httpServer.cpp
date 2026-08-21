#include "httpServer.h"
#include "log.h"
#include "httpRequest.h"
#include "httpResponse.h"
#include "httpContext.h"

void defaultHttpCallback(const HttpRequest&, HttpResponse* resp)
{
	resp->setStatusCode(HttpResponse::k404NotFound);
	resp->setStatusMessage("Not Found");
	resp->setCloseConnection(true);
}

HttpServer::HttpServer(EventLoop *loop,
			const InetAddress &listenAddr,
			const std::string &name,
			TcpServer::Option option)
	:server_(loop, listenAddr, name, option)	
{
	server_.setConnectionCallback(
		std::bind(&HttpServer::onConnection, this, std::placeholders::_1));
	server_.setMessageCallback(
		std::bind(&HttpServer::onMessage, this, 
		std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
}


void HttpServer::start()
{
	LOG_INFO("HttpServer.cpp [%s] starts listening on %s\n", 
			server_.name().c_str(), server_.ipPort().c_str());
	server_.start();
}

void HttpServer::onConnection(const TcpConnectionPtr& conn)
{
	if(conn->connected())
	{
		conn->setContext(HttpContext());
	}
}

void HttpServer::onMessage(const TcpConnectionPtr &conn,
				Buffer *buf, Timestamp receiveTime)
{
	HttpContext *context = std::any_cast<HttpContext>(conn->getMutableContext());
	
	//const std::string ret = buf->getReadAllBufferDataToString();
	//LOG_DEBUG("recv raw data \n%s", ret.c_str());	
	
	if(!context->parseRequest(buf, receiveTime))
	{
		conn->send("HTTP/1.1 400 Bad Request \r\n\r\n");
		conn->shutdown();
	}
	
	if(context->getAll())
	{
		onRequest(conn, context->request());
		context->reset();
	}
}

void HttpServer::onRequest(const TcpConnectionPtr &conn,const HttpRequest &req)
{
	const std::string &connection = req.getHeaders("Connection");
	bool close = connection == "close" 
		|| (req.getVersion() == HttpRequest::kHttp10 && connection != "keep-Alive");
	HttpResponse response(close);
	httpCallback_(req, &response);
	Buffer buf;
	response.appendToBuffer(&buf);
	conn->send(&buf);
	if(response.closeConnection())
	{
		conn->shutdown();
	}
}
