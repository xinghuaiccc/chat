#include "relationservice.hpp"
#include "commconnectpool.h"
#include "connection.h"

RelationServiceImpl::RelationServiceImpl()
{
    // 构造函数目前为空，可以在这里做一些初始化
    std::cout << "RelationServiceImpl constructed." << std::endl;
}

Status RelationServiceImpl::AddFriend(ServerContext* context, const AddFriendRequest* request, google::protobuf::Empty* response)
{
    _friendModel.insert(request->userid(), request->friendid());

    // 可以考虑给双方都发送一条好友添加成功的消息


    return Status::OK;
}


Status RelationServiceImpl::CreateGroup(ServerContext* context, const CreateGroupRequest* request, google::protobuf::Empty* response)
{
    // 存储新创建的群组信息-----此时还未添加到 数据库, 群id还未知
    Group group(-1, request->groupname(), request->groupdesc());

    if (_groupModel.createGroup(group))
    {
        // 创建群后, 存储群组创建人 信息
        _groupModel.addGroup(group.getId(), request->userid(), "creator");
        // 服务器响应 可以自行添加
    }


    return Status::OK;
}


Status RelationServiceImpl::AddGroup(ServerContext* context, const AddGroupRequest* request, google::protobuf::Empty* response)
{
    // 添加群组
    _groupModel.addGroup(request->groupid(), request->userid(), "normal");

    // 服务器响应 可以自行添加

    return Status::OK;
}

