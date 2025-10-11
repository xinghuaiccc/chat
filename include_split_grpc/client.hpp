#ifndef CHAT_CLIENT_HPP
#define CHAT_CLIENT_HPP

#include <grpcpp/grpcpp.h>
#include <thread>
#include <memory>
// 包含 gRPC 生成的文件
#include "user_service.grpc.pb.h" 
#include "message_service.grpc.pb.h"
#include "relation_service.grpc.pb.h"
#include "common.grpc.pb.h"
#include "user.hpp"
#include "group.hpp"
#include "groupuser.hpp"
#include "zookeeperunit.h"

// 使用 gRPC 和 protobuf 的命名空间
using grpc::Channel;
using grpc::ClientContext;
using grpc::Status;
using namespace chatprotocol;

class ChatClient
{
public:
    // // 构造函数，传入服务器地址
    // ChatClient(const std::string& target_address);
    // 构造函数接收一个 map---zooker
    ChatClient();

    // --- 核心业务方法 ---
    // 每个方法都对应一个 RPC 调用，返回 true 表示成功
    bool login(int id, const std::string& password);
    bool reg(const std::string& name, const std::string& password, int* new_user_id); // 通过指针返回新ID
    bool Logout(int user_id);

    bool AddFriend(int user_id, int friend_id); // 添加好友
    bool CreateGroup(int user_id, const std::string& group_name, const std::string& group_desc); // 创建群组
    bool AddGroup(int user_id, int group_id); // 加入群组

    // --- 聊天相关方法 ---
    void StartChatStream(int user_id); // 登录成功后调用，启动聊天流
    void SendChatMessage(const ChatStreamMessage& msg);
    void StopChatStream();

    // 可以在这里存储登录后的用户信息
    UserInfo GetCurrentUser() const { return current_user_; }

    // 获取响应消息response
    std::string GetResponseMessage(const Status& status);

    // 显示当前用户信息
    void showCurrentUserInfo();

    

private:
    // 负责接收服务器推送的聊天消息
    void ReadMessagesThread();

    // gRPC 相关的核心成员
    // 为每个服务创建独立的 Channel 和 Stub
    std::shared_ptr<Channel> user_channel_;
    std::shared_ptr<Channel> relation_channel_;
    std::shared_ptr<Channel> message_channel_;
    std::unique_ptr<Userservice::Stub> userstub_;
    std::unique_ptr<Messageservice::Stub> messagestub_;
    std::unique_ptr<Relationservice::Stub> relationstub_;

    // 用于 ChatStream 的成员
    std::unique_ptr<grpc::ClientReaderWriter<ChatStreamMessage, ChatStreamMessage>> stream_;
    ClientContext stream_context_;
    std::thread reader_thread_;
    std::atomic<bool> is_stream_active_{ false };

    // 存储当前登录用户的信息
    UserInfo current_user_;

    // 存储好友列表和群组列表 ---  上面那个懒得改, 先用protobuf的吧
    std::vector<User> g_currentUserFriendsList; // 存储好友列表
    std::vector<Group> g_currentUserGroupsList; // 存储群组列表

    Hzh::ZkClient zk_client;
};

#endif // CHAT_CLIENT_HPP