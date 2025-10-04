#include <iostream>
#include <string>
#include <memory>
#include <grpcpp/grpcpp.h>

// 包含我们刚刚编写的服务实现类
#include "chatservice_impl.hpp"

void RunServer() {
    // 1. 定义服务器监听的地址和端口
    std::string server_address("0.0.0.0:6000");
    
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

int main(int argc, char** argv) {
    // (可选) 在这里可以初始化数据库连接池等全局资源
    // ConnectionPool::getConnectionPool();

    RunServer();
    
    return 0;
}