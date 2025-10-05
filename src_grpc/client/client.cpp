#include "client.hpp"
#include <iostream>

ChatClient::ChatClient(const std::string& target_address) {
    // 创建一个 gRPC 通道，连接到服务器
    channel_ = grpc::CreateChannel(target_address, grpc::InsecureChannelCredentials());
    // 通过通道创建一个 stub 对象，这是调用 RPC 的句柄
    stub_ = Chatservice::NewStub(channel_);
    std::cout << "Client connected to " << target_address << std::endl;
}

// 实现 Login 方法
bool ChatClient::login(int id, const std::string& password) {
    // 1. 准备请求数据
    LoginRequest request;
    request.set_id(id);
    request.set_password(password);

    // 2. 准备接收响应的对象
    LoginResponse response;
    
    // 3. 创建 RPC 调用的上下文
    ClientContext context;

    // 4. 发起 RPC 调用，这是一个同步阻塞调用
    std::cout << "Sending Login request for user " << id << "..." << std::endl;
    Status status = stub_->login(&context, request, &response);

    // 5. 处理调用结果
    if (status.ok()) {
        if (response.response().errnochat() == 0) {
            std::cout << "Login successful! Welcome, " << response.name() << std::endl;
            // 存储当前用户信息
            current_user_.set_id(response.id());
            current_user_.set_name(response.name());
            return true;
        } else {
            std::cerr << "Login failed: " << response.response().errmsg() << std::endl;
            return false;
        }
    } else {
        std::cerr << "gRPC call failed: " << status.error_message() << std::endl;
        return false;
    }
}

// 实现 Register 方法
bool ChatClient::reg(const std::string& name, const std::string& password, int* new_user_id) {
    RegisterRequest request;
    request.set_name(name);
    request.set_password(password);

    RegisterResponse response;
    ClientContext context;

    std::cout << "Sending Register request for user " << name << "..." << std::endl;
    Status status = stub_->reg(&context, request, &response);

    if (status.ok()) {
        if (response.response().errnochat() == 0) {
            *new_user_id = response.id();
            std::cout << "Register successful! Your new user ID is: " << *new_user_id << std::endl;
            return true;
        } else {
            std::cerr << "Register failed: " << response.response().errmsg() << std::endl;
            return false;
        }
    } else {
        std::cerr << "gRPC call failed: " << status.error_message() << std::endl;
        return false;
    }
}

// 实现 Logout 方法
bool ChatClient::Logout(int user_id) {
    LogoutRequest request;
    request.set_id(user_id);

    google::protobuf::Empty response; // 接收一个空响应
    ClientContext context;

    std::cout << "Sending Logout request for user " << user_id << "..." << std::endl;
    Status status = stub_->Logout(&context, request, &response);

    if (status.ok()) {
        std::cout << "Logout successful." << std::endl;
        // 停止聊天流
        this->StopChatStream();
        return true;
    } else {
        std::cerr << "gRPC call failed: " << status.error_message() << std::endl;
        return false;
    }
}


// --- 聊天流的实现 (暂时为空框架) ---
void ChatClient::StartChatStream(int user_id) {
    // TODO: 实现启动聊天流的逻辑
    std::cout << "Starting chat stream for user " << user_id << "..." << std::endl;
}

void ChatClient::SendChatMessage(const ChatStreamMessage& msg) {
    // TODO: 实现发送消息的逻辑
}

void ChatClient::StopChatStream() {
    // TODO: 实现停止聊天流的逻辑
    std::cout << "Stopping chat stream..." << std::endl;
}

void ChatClient::ReadMessagesThread() {
    // TODO: 实现接收线程的逻辑
}