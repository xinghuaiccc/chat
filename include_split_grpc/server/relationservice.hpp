#ifndef RELSERVICE_IMPL_H
#define RELSERVICE_IMPL_H


#include <grpcpp/grpcpp.h>
#include <iostream>
#include <string>

// 1. 包含 gRPC 生成的服务头文件
#include "common.grpc.pb.h"
#include "relation_service.grpc.pb.h"

// 2. 包含所有的业务 model 头文件
#include <unordered_map>
#include <functional>
using namespace std;

#include "usermodel.hpp"
#include "friendmodel.hpp"
#include "groupmodel.hpp"
#include "redis.hpp"
#include "zookeeperunit.h"

// 使用 gRPC 和 定义的 protobuf 的命名空间
using grpc::ServerContext;
using grpc::ServerReaderWriter;
using grpc::Status;
using namespace chatprotocol;



// 3. 定义服务实现类
// 必须 'public' 继承自 gRPC 生成的 Chatservice::Service
class RelationServiceImpl final : public chatprotocol::Relationservice::Service
{
public:
    // 构造函数，可以在这里初始化 model 对象
    RelationServiceImpl();

    
    Status AddFriend(ServerContext* context, const AddFriendRequest* request, google::protobuf::Empty* response) override;
    Status CreateGroup(ServerContext* context, const CreateGroupRequest* request, google::protobuf::Empty* response) override;
    Status AddGroup(ServerContext* context, const AddGroupRequest* request, google::protobuf::Empty* response) override;




private:
 
    // 好友操作对象
    FriendModel _friendModel;

    // 处理群组业务
    GroupModel _groupModel;

};

#endif 


