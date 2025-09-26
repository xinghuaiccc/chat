#include <muduo/net/TcpClient.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/InetAddress.h>
#include <muduo/base/Logging.h>
#include <iostream>
#include <string>

using namespace muduo;
using namespace muduo::net;

int main()
{
    Logger::setLogLevel(Logger::DEBUG);

    EventLoop loop;
    InetAddress serverAddr("127.0.0.1", 6000);  // 根据需要改为服务器 IP
    TcpClient client(&loop, serverAddr, "TestClient");

    client.setConnectionCallback(
        [](const TcpConnectionPtr& conn){
            if (conn->connected())
            {
                LOG_INFO << "Connected to server: " << conn->peerAddress().toIpPort();
                conn->send("Hello from client\n");
            }
            else
            {
                LOG_INFO << "Disconnected from server";
            }
        });

    client.setMessageCallback(
        [](const TcpConnectionPtr& conn, Buffer* buf, Timestamp){
            std::string msg(buf->retrieveAllAsString());
            LOG_INFO << "Server replied: " << msg;
        });

    client.connect();
    loop.loop();

    return 0;
}
