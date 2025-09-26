#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/InetAddress.h>
#include <muduo/base/Logging.h>
#include <iostream>

using namespace muduo;
using namespace muduo::net;

void onConnection(const TcpConnectionPtr& conn)
{
    if (conn->connected())
    {
        LOG_INFO << "Connection UP: " << conn->peerAddress().toIpPort();
    }
    else
    {
        LOG_INFO << "Connection DOWN: " << conn->peerAddress().toIpPort();
    }
}

void onMessage(const TcpConnectionPtr& conn, Buffer* buf, Timestamp)
{
    std::string msg(buf->retrieveAllAsString());
    LOG_INFO << "Received: " << msg;
    conn->send(msg);  // 回显
}

int main()
{
    Logger::setLogLevel(Logger::DEBUG);  // Muduo debug 日志

    EventLoop loop;
    InetAddress listenAddr(6000);
    TcpServer server(&loop, listenAddr, "EchoServer");

    server.setConnectionCallback(onConnection);
    server.setMessageCallback(onMessage);

    // 不主动断开空闲连接
    server.setThreadNum(1);  // 单线程测试
    server.start();

    LOG_INFO << "EchoServer started on port 6000";
    loop.loop();

    return 0;
}
