#include <iostream>
#include <string>
#include <memory>
#include <grpcpp/grpcpp.h>
#include "commconnectpool.h"
#include "connection.h"

#include "chatservice_impl.hpp"

void RunServer(string &ip, uint16_t &port) {
    // 1. 定义服务器监听的地址和端口
    // char *ipport = new char[32];
    // sprintf(ipport, "%s:%d", ip.c_str(), port);
    string ipport = ip + ":" + std::to_string(port);
    std::string server_address(ipport);
    
    // 2. 创建我们的服务实现类的实例
    ChatServiceImpl service;

    // 3. 使用 gRPC 的 ServerBuilder 来配置和构建服务器
    grpc::ServerBuilder builder;
    
    //    a. 添加监听端口。
    //       grpc::InsecureServerCredentials() 表示我们不使用 SSL/TLS 加密
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    
    //    b. 注册我们的服务。gRPC 服务器可以同时托管多个服务。
    builder.RegisterService(&service);
    
    // 4. 构建并启动 gRPC 服务器
    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    std::cout << "Server listening on " << server_address << std::endl;
    
    // 5. 等待服务器关闭。
    //    这将阻塞主线程，使服务器持续运行，直到被外部信号（如 Ctrl+C）终止。
    server->Wait();
}

int main(int argc, char** argv) 
{
    if(argc < 3)
    {
        cerr << "command invalid example ./bin/chatserver"<<endl;
        exit(-1);
    }
    // 解析通过命令行参数传递的ip和port
    std::string ip = argv[1];
    uint16_t port = atoi(argv[2]);

    ConnectionPool::getConnectionPool();
    std::cout << "数据库连接池初始化完成!" << std::endl;

    RunServer(ip, port);
    
    return 0;
}