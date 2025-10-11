#ifndef USERSERVICE_IMPL_H
#define USERSERVICE_IMPL_H


#include <grpcpp/grpcpp.h>
#include <iostream>
#include <string>

// 1. 包含 gRPC 生成的服务头文件
#include "common.grpc.pb.h"
#include "user_service.grpc.pb.h"

// 2. 包含所有的业务 model 头文件
#include <unordered_map>
#include <functional>
using namespace std;

#include "usermodel.hpp"
#include "offlinemessagemodel.hpp"
#include "friendmodel.hpp"
#include "groupmodel.hpp"
#include "redis.hpp"
#include "zookeeperunit.h"

// 使用 gRPC 和 定义的 protobuf 的命名空间
using grpc::ServerContext;
using grpc::ServerReaderWriter;
using grpc::Status;
using namespace chatprotocol;

// 关于rpc双向流的部分
using UserStream = ServerReaderWriter<ChatStreamMessage, ChatStreamMessage>;
struct UserSession
{
    UserStream* stream;
    ServerContext* context;
};

class UserServiceImpl final : public chatprotocol::Userservice::Service
{
public:
    // 构造函数，可以在这里初始化 model 对象
    UserServiceImpl();

    // 4. 声明要实现的每一个 RPC 方法
    //    方法签名必须和 .grpc.pb.h 文件中的虚函数完全一致-----其内部的class Chatservice final的  class Service : public ::grpc::Service
    // 第一个参数是固定的, 是 ServerContext*, 用于获取 RPC 调用的上下文信息
    // 剩下的参数是 protobuf 消息类型的指针, 分别表示请求和响应消息
    Status login(ServerContext* context, const LoginRequest* request, LoginResponse* response) override;
    Status reg(ServerContext* context, const RegisterRequest* request, RegisterResponse* response) override;
    Status Logout(ServerContext* context, const LogoutRequest* request, google::protobuf::Empty* response) override;



private:
    // 5. 将旧 ChatService 中的业务 model 作为成员变量
    //    这样 gRPC 方法就可以调用它们来处理业务

    // // 存储消息id 和 其对应的 业务处理方法
    // unordered_map<int, MsgHandler> _msghandlermap; // #4

    // 注册业务测试
    // 数据操作类对象
    UserModel _usermodel;

    // //定义互斥锁, 保证_userConnMap安全
    // mutex _connMutex;

    // //存储在线用户的 连接信息
    // unordered_map<int, TcpConnectionPtr> _userConnMap; // 只有登录成功了, 才会存储

    // 好友操作对象
    FriendModel _friendModel;

    // 处理群组业务
    GroupModel _groupModel;

        // 离线消息操作对象
    OfflineMessageModel _offlineMsg;

    // 保护_user_streams 的互斥锁
    std::mutex _sessions_mutex;
    // 新的“路由表”：从 user_id 映射到该用户的 gRPC stream 指针+context上下文
    std::unordered_map<int, UserSession> _user_sessions;

    // --- 3. 辅助方法的声明 ---
    // 根据用户id 获取用户的 gRPC stream 指针
    void addUserSession(int user_id, const UserSession& session);
    void removeUserSession(int user_id);
    void cancelUserSession(int user_id);
};

#endif 


