#include "chatservice_impl.hpp"
#include "commconnectpool.h"
#include "connection.h"

ChatServiceImpl::ChatServiceImpl()
{
    // 构造函数目前为空，可以在这里做一些初始化
    std::cout << "ChatServiceImpl constructed." << std::endl;
}


// 实现 Login RPC 方法
Status ChatServiceImpl::login(ServerContext* context, const LoginRequest* request, LoginResponse* response)
{
    // request是客户端发送的登录请求，包含用户名和密码
    std::cout << "Handling Login RPC for user ID: " << request->id() << std::endl;
    // 下面的代码 95% 的复用, 只有序列化部分 直接使用接口 request 和 response
    int id = request->id();
    string pwd = request->password();

    User user = _usermodel.query(id);


    if (user.getId() == id && user.getPwd() == pwd) // id默认为-1
    {

        if (user.getState() == "online") // 用户在线, 不允许重复登录
        {

            response->mutable_response()->set_errnochat(2);
            response->mutable_response()->set_errmsg("this count is using, input another!");
        }
        else // 登陆成功
        {
            // // 存储用户登录信息
            // // _userConnMap.insert({id, conn});
            // {
            //     lock_guard<mutex> lock(_connMutex); // 自动解锁
            //     _userConnMap.emplace(id, conn);
            // }

            // // id用户登陆成功, 向redis订阅id channel
            // _redis.subscribe(id);

            // // 存储用户状态信息---------在流里存储
            // this->addUserSession(id, UserSession{context, nullptr}); // 先不存stream，等ChatStream再存

            // 以流式登录成功, 更新用户状态信息
            // user.setState("online");      // 登录成功, 更新状态
            // _usermodel.updateState(user); // 刷新状态



            // json response;
            // response["msgid"] = LOGIN_MSG_ACK;
            // response["errno"] = 0;
            // response["id"] = user.getId();
            // response["name"] = user.getName();
            response->mutable_response()->set_errnochat(0);
            response->set_id(user.getId());
            response->set_name(user.getName());


            // 查询好友列表并返回
            vector<User> uservec = _friendModel.query(id);
            if (!uservec.empty())
            {
                // response["friends"] = uservec; // 这是不行的, 因为是自定义类型
                // map也不行, 因为map的value 不确定
                // vector<string> vec;
                for (auto& user : uservec)
                {
                    // json js;
                    // js["id"] = user.getId();
                    // js["name"] = user.getName();
                    // js["state"] = user.getState();
                    // vec.push_back(js.dump());
                    chatprotocol::UserInfo* friend_info = response->add_friends();   // repeated的add方法
                    friend_info->set_id(user.getId());
                    friend_info->set_name(user.getName());
                    friend_info->set_state(user.getState());
                }
                // response["friends"] = vec; // 好友列表
            }

            // 查询群组列表
            vector<Group> groupVec = _groupModel.queryGroups(id);
            if (!groupVec.empty())
            {
                // vector<string> vec;
                for (auto& groupl : groupVec)
                {
                    // json js;
                    // js["id"] = groupl.getId();
                    // js["groupname"] = groupl.getName();
                    // js["groupdesc"] = groupl.getDesc();
                    chatprotocol::GroupInfo* group_info = response->add_groups();
                    group_info->set_id(groupl.getId());
                    group_info->set_groupname(groupl.getName());
                    group_info->set_groupdesc(groupl.getDesc());


                    vector<string> usersvec;
                    for (auto& user : groupl.getUsers())
                    {
                        // json jsu;
                        // jsu["id"] = user.getId();
                        // jsu["name"] = user.getName();
                        // jsu["state"] = user.getState();
                        // jsu["role"] = user.getRole();
                        // usersvec.push_back(jsu.dump());
                        chatprotocol::GroupUserInfo* user_info = group_info->add_users();
                        user_info->set_id(user.getId());
                        user_info->set_name(user.getName());
                        user_info->set_state(user.getState());
                        user_info->set_role(user.getRole());
                    }
                    // js["users"] = usersvec;
                    // vec.push_back(js.dump());

                }
                // response["groups"] = vec; // 群组列表
            }

            // 查询离线消息
            vector<string> vec = _offlineMsg.query(id);
            if (!vec.empty())
            {
                // response["offlinemsg"] = vec; // 离线消息  js可以直接序列化容器
                for (auto& msg : vec)
                {
                    // 要确保是 ChatStreamMessage 类型
                    // 这个方法会为 repeated 字段在内部创建一个新的、空的 ChatStreamMessage 对象， 并返回一个指向它的指针。
                    ChatStreamMessage* new_msg = response->add_offlinemsg();

                    // msg (string) → 反序列化 → ChatStreamMessage 对象
                    if (!new_msg->ParseFromString(msg))
                    {
                        std::cerr << "Failed to parse offline message for user " << id << std::endl;
                    }
                    // response->add_offlinemsg(msg);
                }
                // 离线消息发送完毕, 删除离线消息
                _offlineMsg.remove(id);
                // cout<<"离线消息删除成功!"<<endl;
            }
        }

    }
    else
    {
        // 登录失败
        if (user.getId() == -1) // 没找到
        {
            // json response;
            // response["msgid"] = LOGIN_MSG_ACK;
            // response["errno"] = 1;
            // response["errmsg"] = "id or account is invalid!-----用户名不存在!";
            // conn->send(response.dump());
            response->mutable_response()->set_errnochat(1);
            response->mutable_response()->set_errmsg("id or account is invalid!");
        }
        else if (user.getPwd() != pwd)
        {
            // json response;
            // response["msgid"] = chatprotocol::Envelope::LOGIN_MSG_ACK;
            // response["errno"] = 3;
            // response["errmsg"] = "password is error!-----密码错误!";
            // conn->send(response.dump());
            response->mutable_response()->set_errnochat(3);
            response->mutable_response()->set_errmsg("password is error!");
        }
    }
    // // 6. 将响应消息序列化为 string 并发送
    // string res_str;
    // res_env.SerializeToString(&res_str);
    // conn->send(res_str);

    // 返回 Status::OK
    //    gRPC 会自动将填充好的 response 对象发送回客户端
    return Status::OK;
}

// 实现 Register RPC 方法
Status ChatServiceImpl::reg(ServerContext* context, const RegisterRequest* request, RegisterResponse* response)
{
    User user;
    user.setName(request->name());
    user.setPwd(request->password());
    bool state = _usermodel.insert(user);


    if (state)
    {
        // 注册成功
        // json response;
        // response["msgid"] = REG_MSG_ACK;
        // response["errno"] = 0;
        // response["id"] = user.getId();
        // conn->send(response.dump());
        response->mutable_response()->set_errnochat(0);
        response->set_id(user.getId());
    }
    else
    {
        // 注册失败
        // json response;
        // response["msgid"] = chatprotocol::Envelope::REG_MSG_ACK;
        // response["errno"] = 1;
        // conn->send(response.dump());
        response->mutable_response()->set_errnochat(1);
    }

    return Status::OK;
}

void ChatServiceImpl::addUserSession(int user_id, const UserSession& session)
{
    std::lock_guard<std::mutex> lock(_sessions_mutex);
    _user_sessions[user_id] = session;
}

void ChatServiceImpl::removeUserSession(int user_id)
{
    std::lock_guard<std::mutex> lock(_sessions_mutex);
    _user_sessions.erase(user_id);
}

// void ChatServiceImpl::sendMessageToUser(int user_id, const ChatStreamMessage& msg) {
//     UserStream* target_stream = nullptr;

//     {
//         std::lock_guard<std::mutex> lock(_sessions_mutex);
//         auto it = _user_sessions.find(user_id);
//         if (it != _user_sessions.end()) {
//             target_stream = it->second.stream;
//         }
//     }

//     if (target_stream) {
//         target_stream->Write(msg);
//     } else {
//         // TODO: Redis / 离线消息逻辑
//     }
// }

// 新的sendMessageToUser实现
// sendMessageToUser 方法保持不变，它负责查找并写入 stream
void ChatServiceImpl::sendMessageToUser(int user_id, const ChatStreamMessage& msg)
{
    UserStream* target_stream = nullptr;

    {
        std::lock_guard<std::mutex> lock(_sessions_mutex);
        auto it = _user_sessions.find(user_id);
        if (it != _user_sessions.end())
        {
            target_stream = it->second.stream;
        }
    }

    if (target_stream)
    {
        // gRPC 的 Write 操作是线程安全的
        bool success = target_stream->Write(msg);
        if (!success)
        {
            std::cerr << " 向用户 " << user_id << " 写入流失败，可能连接已断开。" << std::endl;
        }
    }
    else
    {
        std::cout << "  -  用户 " << user_id << " 不在本机或已离线，消息将存为离线消息。" << std::endl;
        std::string msg_str;
        if (msg.SerializeToString(&msg_str))
        {
            _offlineMsg.insert(user_id, msg_str);
        }
    }
}


void ChatServiceImpl::cancelUserSession(int user_id)
{
    ServerContext* stream_context = nullptr;
    {
        std::lock_guard<std::mutex> lock(_sessions_mutex);
        auto it = _user_sessions.find(user_id);
        if (it != _user_sessions.end())
        {
            stream_context = it->second.context;
        }
        // 无论是否找到，都从 map 中移除，因为业务上他已经注销了
        _user_sessions.erase(user_id);
    }

    if (stream_context)
    {
        std::cout << "Found active session for user " << user_id << ". Cancelling it." << std::endl;
        stream_context->TryCancel(); // 主动取消流
    }
}


Status ChatServiceImpl::Logout(ServerContext* context, const LogoutRequest* request, google::protobuf::Empty* response)
{
    // User user;
    // {
    //     lock_guard<mutex> lock(_connMutex);
    //     for (auto it = _userConnMap.begin(); it != _userConnMap.end(); ++it)
    //     {
    //         if (it->second == conn)
    //         {
    //             user.setId(it->first);
    //             _userConnMap.erase(it);
    //             break;
    //         }
    //     }
    // }
    // _redis.unsubscribe(user.getId());
    // if (user.getId() != -1)
    // {
    //     // 更新用户状态信息
    //     user.setState("offline");
    //     _usermodel.updateState(user);
    // }

    // 逻辑不同, muduo 版本的 Logout 是通过 conn 找到 userId, 然后更新状态
    // 但是 grpc 可以通过 request 直接传递 userId
    int user_id = request->id();
    std::cout << "Handling Logout RPC for user ID: " << user_id << std::endl;

    // 1. 更新数据库状态
    _usermodel.updateState(User(user_id, "", "", "offline"));

    // 2. 主动取消并移除该用户的会话
    this->cancelUserSession(user_id);

    return Status::OK;

}


void ChatServiceImpl::reset()
// 服务器异常退出处理, 重置用户状态函数
{
    // std::cout << "重置用户状态开始..." << std::endl;
    // 更新所有用户的状态----把在线用户都设置为离线
    _usermodel.resetState();

    // std::cout << "重置用户状态结束!" << std::endl;
    // 关闭数据库连接池
    ConnectionPool::getConnectionPool()->Close();
}


// ChatStream 的核心实现
Status ChatServiceImpl::ChatStream(ServerContext* context, UserStream* stream)
{

    int user_id = -1;

    // --- 1. 会话建立与认证 ---
    // 阻塞等待客户端的第一条认证消息
    ChatStreamMessage initial_msg;
    if (stream->Read(&initial_msg) && initial_msg.has_one_chat() && initial_msg.one_chat().fromid() > 0)
    {
        user_id = initial_msg.one_chat().fromid();
        std::cout << "[上线] 用户 " << user_id << " 已连接到 ChatStream。" << std::endl;

        // 将会话信息存入我们的在线用户路由表
        UserSession session = { stream, context };
        this->addUserSession(user_id, session);

        // 更新数据库状态
        _usermodel.updateState(User(user_id, "", "", "online"));
    }
    else
    {
        std::cerr << "[错误] ChatStream 认证失败或客户端过早断开。" << std::endl;
        return Status(grpc::StatusCode::UNAUTHENTICATED, "Authentication failed.");
    }

    // --- 2. 循环处理客户端的上行消息 (读取循环) ---
    // 这个 while 循环会一直阻塞在这里，代表了整个会话的持续时间
    ChatStreamMessage received_msg;
    while (stream->Read(&received_msg))
    {

        // a. 处理私聊消息
        if (received_msg.has_one_chat())
        {
            const auto& chat = received_msg.one_chat();
            std::cout << " 收到来自 " << chat.fromid() << " 的私聊消息，转发给 " << chat.toid() << std::endl;
            // 调用我们封装好的推送方法
            this->sendMessageToUser(chat.toid(), received_msg);
        }
        // b. 处理群聊消息
        else if (received_msg.has_group_chat())
        {
            const auto& group_chat = received_msg.group_chat();
            std::cout << " 收到来自 " << group_chat.userid() << " 的群聊消息 (群ID: " << group_chat.groupid() << ")" << std::endl;

            std::vector<int> member_ids = _groupModel.queryGroupUsers(group_chat.userid(), group_chat.groupid());
            for (int member_id : member_ids)
            {
                if (member_id != group_chat.userid())
                { // 不转发给自己
                    this->sendMessageToUser(member_id, received_msg);
                }
            }
        }
        // c. (未来) 处理心跳等其他消息
        // else if (received_msg.has_heartbeat()) { ... }
    }

    // --- 3. 会话结束与清理 ---
    // 能执行到这里，说明上面的 stream->Read() 返回了 false，即连接已断开
    if (user_id != -1)
    {
        std::cout << "[下线] 用户 " << user_id << " 的连接已断开。正在清理..." << std::endl;

        // 执行下线业务逻辑
        this->removeUserSession(user_id);
        _usermodel.updateState(User(user_id, "", "", "offline"));
    }

    return Status::OK;
}

Status ChatServiceImpl::AddFriend(ServerContext* context, const AddFriendRequest* request, google::protobuf::Empty* response)
{
    _friendModel.insert(request->userid(), request->friendid());

    // 可以考虑给双方都发送一条好友添加成功的消息


    return Status::OK;
}


Status ChatServiceImpl::CreateGroup(ServerContext* context, const CreateGroupRequest* request, google::protobuf::Empty* response)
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


Status ChatServiceImpl::AddGroup(ServerContext* context, const AddGroupRequest* request, google::protobuf::Empty* response)
{
    // 添加群组
    _groupModel.addGroup(request->groupid(), request->userid(), "normal");

    // 服务器响应 可以自行添加

    return Status::OK;
}


