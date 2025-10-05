#ifndef CHAT_CLIENT_HPP
#define CHAT_CLIENT_HPP

#include <grpcpp/grpcpp.h>
#include <thread>
#include <memory>
// 包含 gRPC 生成的文件
#include "chatproto.grpc.pb.h" 

// 使用 gRPC 和 protobuf 的命名空间
using grpc::Channel;
using grpc::ClientContext;
using grpc::Status;
using namespace chatprotocol;

class ChatClient {
public:
    // 构造函数，传入服务器地址
    ChatClient(const std::string& target_address);

    // --- 核心业务方法 ---
    // 每个方法都对应一个 RPC 调用，返回 true 表示成功
    bool login(int id, const std::string& password);
    bool reg(const std::string& name, const std::string& password, int* new_user_id); // 通过指针返回新ID
    bool Logout(int user_id);

    // --- 聊天相关方法 ---
    void StartChatStream(int user_id); // 登录成功后调用，启动聊天流
    void SendChatMessage(const ChatStreamMessage& msg);
    void StopChatStream();

    // 可以在这里存储登录后的用户信息
    UserInfo GetCurrentUser() const { return current_user_; }

private:
    // 负责接收服务器推送的聊天消息
    void ReadMessagesThread();

    // gRPC 相关的核心成员
    std::shared_ptr<Channel> channel_;
    std::unique_ptr<Chatservice::Stub> stub_;

    // 用于 ChatStream 的成员
    std::unique_ptr<grpc::ClientReaderWriter<ChatStreamMessage, ChatStreamMessage>> stream_;
    ClientContext stream_context_;
    std::thread reader_thread_;
    std::atomic<bool> is_stream_active_{false};

    // 存储当前登录用户的信息
    UserInfo current_user_;
};

#endif // CHAT_CLIENT_HPP