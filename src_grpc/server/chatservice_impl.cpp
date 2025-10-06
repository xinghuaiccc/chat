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

            user.setState("online");      // 登录成功, 更新状态
            _usermodel.updateState(user); // 刷新状态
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
                    response->add_offlinemsg(msg);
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

void ChatServiceImpl::addUserSession(int user_id, const UserSession& session) {
    std::lock_guard<std::mutex> lock(_sessions_mutex);
    _user_sessions[user_id] = session;
}

void ChatServiceImpl::removeUserSession(int user_id) {
    std::lock_guard<std::mutex> lock(_sessions_mutex);
    _user_sessions.erase(user_id);
}

void ChatServiceImpl::sendMessageToUser(int user_id, const ChatStreamMessage& msg) {
    UserStream* target_stream = nullptr;
    
    {
        std::lock_guard<std::mutex> lock(_sessions_mutex);
        auto it = _user_sessions.find(user_id);
        if (it != _user_sessions.end()) {
            target_stream = it->second.stream;
        }
    }

    if (target_stream) {
        target_stream->Write(msg);
    } else {
        // TODO: Redis / 离线消息逻辑
    }
}


void ChatServiceImpl::cancelUserSession(int user_id) {
    ServerContext* stream_context = nullptr;
    {
        std::lock_guard<std::mutex> lock(_sessions_mutex);
        auto it = _user_sessions.find(user_id);
        if (it != _user_sessions.end()) {
            stream_context = it->second.context;
        }
        // 无论是否找到，都从 map 中移除，因为业务上他已经注销了
        _user_sessions.erase(user_id);
    }

    if (stream_context) {
        std::cout << "Found active session for user " << user_id << ". Cancelling it." << std::endl;
        stream_context->TryCancel();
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
