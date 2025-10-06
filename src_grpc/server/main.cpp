// #include <iostream>
// #include <string>
// #include <memory>
// #include <grpcpp/grpcpp.h>
// #include "commconnectpool.h"
// #include "connection.h"

// #include "chatservice_impl.hpp"
// #include <signal.h>

// // void RunServer(string& ip, uint16_t& port)
// // {
// //     // 1. 定义服务器监听的地址和端口
// //     // char *ipport = new char[32];
// //     // sprintf(ipport, "%s:%d", ip.c_str(), port);
// //     string ipport = ip + ":" + std::to_string(port);
// //     std::string server_address(ipport);

// //     // 2. 创建我们的服务实现类的实例
// //     ChatServiceImpl service;

// //     // 3. 使用 gRPC 的 ServerBuilder 来配置和构建服务器
// //     grpc::ServerBuilder builder;

// //     //    a. 添加监听端口。
// //     //       grpc::InsecureServerCredentials() 表示我们不使用 SSL/TLS 加密
// //     builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());

// //     //    b. 注册我们的服务。gRPC 服务器可以同时托管多个服务。
// //     builder.RegisterService(&service);

// //     // 4. 构建并启动 gRPC 服务器
// //     std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
// //     std::cout << "Server listening on " << server_address << std::endl;

// //     // 5. 等待服务器关闭。
// //     //    这将阻塞主线程，使服务器持续运行，直到被外部信号（如 Ctrl+C）终止。
// //     server->Wait();
// // }

// // 全局指针，仅用于信号处理器
// std::unique_ptr<grpc::Server> g_server_ptr;

// // 安全的信号处理器，只做一件事：发起关闭
// void signal_handler(int signum) {
//     std::cout << "\nCaught signal " << signum << ". Initiating graceful shutdown..." << std::endl;
//     if (g_server_ptr) {
//         // Shutdown() 是异步的，它会使 Wait() 返回
//         g_server_ptr->Shutdown();
//     }
// }

// void RunServer(const std::string& server_address) {
//     ChatServiceImpl service;
    
//     grpc::ServerBuilder builder;
//     builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
//     builder.RegisterService(&service);
    
//     g_server_ptr = builder.BuildAndStart();
//     std::cout << "Server listening on " << server_address << std::endl;
    
//     // 1. 主线程在这里阻塞，等待 Shutdown() 的调用
//     g_server_ptr->Wait();

//     // 2. 一旦 Wait() 返回，说明 Shutdown() 已经被触发
//     //    此时 gRPC 正在等待现有 RPC 完成。
//     //    这是执行我们自己的业务清理逻辑的最佳时机！
//     std::cout << "Server shutting down. Cleaning up business logic..." << std::endl;
//     service.reset(); // 重置用户状态等清理工作
//     std::cout << "Business logic cleanup complete." << std::endl;
// }

// int main(int argc, char** argv)
// {
//     if (argc < 3)
//     {
//         cerr << "command invalid example ./bin/chatserver" << endl;
//         exit(-1);
//     }
//     // 解析通过命令行参数传递的ip和port
//     std::string ip = argv[1];
//     uint16_t port = atoi(argv[2]);
//     string ipport = ip + ":" + std::to_string(port);

//     signal(SIGINT, signal_handler);
//     signal(SIGTERM, signal_handler);
//     ConnectionPool::getConnectionPool();
//     std::cout << "数据库连接池初始化完成!" << std::endl;

//     RunServer(ipport);
//     std::cout << "grpc服务器关闭" << std::endl;

//     return 0;
// }


#include <iostream>
#include <string>
#include <memory>
#include <thread>         // 用于多线程
#include <mutex>          // 用于互斥锁
#include <condition_variable> // 用于条件变量
#include <csignal>        // 用于信号处理
#include <atomic>         // 用于原子操作
#include <grpcpp/grpcpp.h>

// 假设这些头文件已正确定义和实现
#include "chatservice_impl.hpp"
#include "commconnectpool.h"
#include "connection.h"

// --- 用于优雅关闭的全局变量 ---

// 使用原子指针来安全地在线程间共享 Server 实例。
// 主线程创建 Server 后会设置它，关闭线程会读取它。
// atomic 保证了即使没有锁，对指针的读写操作也是安全的。
std::atomic<grpc::Server*> g_server_ptr(nullptr);

// 用于通知关闭线程的条件变量和互斥锁
std::condition_variable g_shutdown_cv;
std::mutex g_shutdown_mutex;
bool g_shutdown_flag = false; // 关闭标志

// --- 信号处理器函数 ---
// 它的职责非常单一和安全：设置标志位，并通知等待的线程。
// 信号处理器中应避免执行复杂或可能阻塞的操作。
void signal_handler(int signum)
{
    std::cout << "\n接收到信号 " << signum << "。正在准备优雅地关闭服务器..." << std::endl;
    
    // 使用 lock_guard 来安全地修改共享的标志位
    {
        std::lock_guard<std::mutex> lock(g_shutdown_mutex);
        g_shutdown_flag = true;
    }
    // 唤醒可能正在等待的关闭线程
    g_shutdown_cv.notify_one();
}

// --- 服务器运行函数 ---
void RunServer(const std::string& ip, uint16_t port)
{
    // 1. 定义服务器监听的地址
    std::string server_address = ip + ":" + std::to_string(port);
    ChatServiceImpl service; // 我们的服务实现

    // 2. 配置和构建 gRPC 服务器
    grpc::ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);

    // 使用 std::unique_ptr 来管理服务器对象的生命周期，确保资源被自动释放
    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());

    // 检查服务器是否成功启动
    if (server == nullptr) {
        std::cerr << "服务器启动失败，监听地址: " << server_address << std::endl;
        return;
    }
    
    // 3. 将创建好的服务器实例的裸指针存入全局原子变量中，以便关闭线程可以访问
    g_server_ptr.store(server.get());
    
    std::cout << "服务器已启动，正在监听 " << server_address << std::endl;

    // 4. 创建并启动一个专门用于处理关闭逻辑的线程
    std::thread shutdown_thread([]() {
        // 创建一个 unique_lock 以配合条件变量使用
        std::unique_lock<std::mutex> lock(g_shutdown_mutex);
        
        // 调用 wait 方法，该方法会阻塞当前线程，直到 g_shutdown_flag 变为 true
        g_shutdown_cv.wait(lock, [] { return g_shutdown_flag; });

        // 一旦被唤醒，说明需要关闭服务器
        grpc::Server* server_instance = g_server_ptr.load(); // 从原子变量安全地读取服务器指针
        if (server_instance) {
            std::cout << "正在关闭 gRPC 服务器..." << std::endl;
            // 调用 Shutdown()，并设置一个超时期限（例如5秒）
            // 这个调用是非阻塞的，它会通知服务器停止接收新请求，并让 Wait() 返回
            server_instance->Shutdown(std::chrono::system_clock::now() + std::chrono::seconds(5));
        }
    });

    // 5. 主线程在这里阻塞，运行服务器的事件循环。
    //    当 shutdown_thread 中的 Shutdown() 被调用后，此处的 Wait() 会返回。
    server->Wait();
    std::cout << "服务器事件循环已退出 (Wait() 返回)。" << std::endl;

    // 6. 等待关闭线程执行完毕，以确保所有关闭逻辑都已完成
    shutdown_thread.join();
    
    // 7. 在服务器完全停止后，执行业务层的清理工作
    //    例如，您之前的代码中有 `service.reset()`，如果 service 有清理方法，应在此处调用
    //    service.CleanupResources();
    service.reset(); // 重置用户状态等清理工作
    std::cout << "业务逻辑清理工作已完成。" << std::endl;
    std::cout << "所有清理工作完成，服务器已完全关闭。" << std::endl;
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        // 提示正确的用法
        std::cerr << "用法: " << argv[0] << " <IP地址> <端口号>" << std::endl;
        return -1;
    }
    
    std::string ip = argv[1];
    uint16_t port = atoi(argv[2]);

    // 注册信号处理器，捕获 Ctrl+C (SIGINT) 和 kill 命令 (SIGTERM)
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // 初始化数据库连接池等资源
    ConnectionPool::getConnectionPool(); // 假设这是单例模式
    std::cout << "数据库连接池初始化完成!" << std::endl;

    // 启动服务器
    RunServer(ip, port);
    
    std::cout << "服务器进程已退出。" << std::endl;
    return 0;
}

