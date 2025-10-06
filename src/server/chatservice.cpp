#include "chatservice.hpp"
#include "commconnectpool.h"
#include "connection.h"
#include "public.hpp"
#include <muduo/base/Logging.h>
using namespace muduo;

#include <vector>
#include <iostream>
using namespace std;

// 获取单例对象的 函数接口
ChatService* ChatService::instance()
{
    static ChatService service; // 线程安全 懒汉式单例
    return &service;
}

// 注册消息以及对应的 handler 回调
ChatService::ChatService()
{
    // 网络模块和业务模块 解耦的核心

    _msghandlermap.insert({ chatprotocol::Envelope::LOGIN_MSG, std::bind(&ChatService::login, this, _1, _2, _3) });

    _msghandlermap.insert({ chatprotocol::Envelope::REG_MSG, std::bind(&ChatService::reg, this, _1, _2, _3) });

    _msghandlermap.insert({ chatprotocol::Envelope::ONE_CHAT_MSG, std::bind(&ChatService::oneChat, this, _1, _2, _3) });

    _msghandlermap.insert({ chatprotocol::Envelope::ADD_FRIEND_MSG, std::bind(&ChatService::addFriend, this, _1, _2, _3) });

    _msghandlermap.insert({ chatprotocol::Envelope::CREATE_GROUP_MSG, std::bind(&ChatService::createGroup, this, _1, _2, _3) });

    _msghandlermap.insert({ chatprotocol::Envelope::ADD_GROUP_MSG, std::bind(&ChatService::addGroup, this, _1, _2, _3) });

    _msghandlermap.insert({ chatprotocol::Envelope::GROUP_CHAT_MSG, std::bind(&ChatService::groupChat, this, _1, _2, _3) });

    _msghandlermap.insert({ chatprotocol::Envelope::LOGINOUT_MSG, std::bind(&ChatService::loginout, this, _1, _2, _3) });

    // redis连接
    if (_redis.connect())
    {
        // 设置上报消息的回调
        _redis.init_notify_message_handler(std::bind(&ChatService::handleRedisSubscribeMessage, this, _1, _2));
    }

}

// 服务器异常退出处理, 重置用户状态函数
void ChatService::reset()
{
    // std::cout << "重置用户状态开始..." << std::endl;
    // 更新所有用户的状态----把在线用户都设置为离线
    _usermodel.resetState();

    // std::cout << "重置用户状态结束!" << std::endl;
    // 关闭数据库连接池
    ConnectionPool::getConnectionPool()->Close();
}

// 获取消息对应的处理器
MsgHandler ChatService::getHandler(int msgid)
{
    // 记录错误日志, msgid 没有对应的事件回调
    auto it = _msghandlermap.find(msgid);
    if (it == _msghandlermap.end())
    {
        // 使用 muduo 自带的日志系统
        // 不要endl, 已经封装了
        // LOG_ERROR<<"msgid: "<<msgid<<"can not find Handler!";

        return [=](const TcpConnectionPtr& conn, const string& msg, Timestamp time)
            {
                LOG_ERROR << "msgid: " << msgid << " can not find Handler!";
            };
    }

    else
    {
        return _msghandlermap[msgid];
    }
}

// 处理登录业务
void ChatService::login(const TcpConnectionPtr& conn, const string& msg, Timestamp time)
{
    // LOG_INFO<<"do login service"; //测试用
    // int id = js["id"];
    // int id = js["id"].get<int>(); // js字符串 转成整型
    // string pwd = js["password"];
    // 1. 从 string 反序列化出 Envelope
    chatprotocol::Envelope envelope;
    envelope.ParseFromString(msg);

    // 2. 从 Envelope 中获取具体的请求消息
    const chatprotocol::LoginRequest& req = envelope.login_request();

    // 3. 使用 Protobuf 提供的 getter 方法获取字段值
    int id = req.id();
    string pwd = req.password();

    User user = _usermodel.query(id);

    // 4. 准备响应消息 (创建一个新的 Envelope)
    chatprotocol::Envelope res_env;
    res_env.set_msgid(chatprotocol::Envelope::LOGIN_MSG_ACK);
    chatprotocol::LoginResponse* response = res_env.mutable_login_response();
    if (user.getId() == id && user.getPwd() == pwd) // id默认为-1
    {

        if (user.getState() == "online") // 用户在线, 不允许重复登录
        {
            // json response;
            // response["msgid"] = chatprotocol::Envelope::LOGIN_MSG_ACK;
            // response["errno"] = 2;
            // response["errmsg"] = "this count is using, input another!----用户已经登录, 不允许重复登录!";
            // conn->send(response.dump());
            response->mutable_response()->set_errnochat(2);
            response->mutable_response()->set_errmsg("this count is using, input another!");
        }
        else // 登陆成功
        {
            // 存储用户登录信息
            // _userConnMap.insert({id, conn});
            {
                lock_guard<mutex> lock(_connMutex); // 自动解锁
                _userConnMap.emplace(id, conn);
            }

            // id用户登陆成功, 向redis订阅id channel
            _redis.subscribe(id);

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
    // 6. 将响应消息序列化为 string 并发送
    string res_str;
    res_env.SerializeToString(&res_str);
    conn->send(res_str);
}

// 处理注册业务
void ChatService::reg(const TcpConnectionPtr& conn, const string& msg, Timestamp time)
{
    // LOG_INFO<<"do reg service"; ////测试用

    // 注册仅需要 name password
    // string name = js["name"];
    // string password = js["password"];
    // 1. 从 string 反序列化出 Envelope
    chatprotocol::Envelope envelope;
    envelope.ParseFromString(msg);
    // 2. 从 Envelope 中获取具体的请求消息
    const chatprotocol::RegisterRequest& req = envelope.reg_request();

    User user;
    user.setName(req.name());
    user.setPwd(req.password());
    bool state = _usermodel.insert(user);

    // 回复
    chatprotocol::Envelope res_env;
    res_env.set_msgid(chatprotocol::Envelope::REG_MSG_ACK);
    chatprotocol::RegisterResponse* response = res_env.mutable_reg_response();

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
    string res_str;
    res_env.SerializeToString(&res_str);
    conn->send(res_str);
}

// 客户端异常退出处理

void ChatService::clientCloseException(const TcpConnectionPtr& conn)
{
    User user;
    {
        lock_guard<mutex> lock(_connMutex);
        for (auto it = _userConnMap.begin(); it != _userConnMap.end(); ++it)
        {
            if (it->second == conn)
            {
                user.setId(it->first);
                _userConnMap.erase(it);
                break;
            }
        }
    }
    _redis.unsubscribe(user.getId());
    if (user.getId() != -1)
    {
        // 更新用户状态信息
        user.setState("offline");
        _usermodel.updateState(user);
    }
}

// 一对一 聊天业务  并进行处理器绑定
void ChatService::oneChat(const TcpConnectionPtr& conn, const string& msg, Timestamp time)
{
    // int toid = js["to"].get<int>();
    chatprotocol::Envelope envelope;
    envelope.ParseFromString(msg);
    const chatprotocol::OneChatMessage& req = envelope.one_chat_message();

    {
        lock_guard<mutex> lock(_connMutex);
        auto it = _userConnMap.find(req.toid());
        if (it != _userConnMap.end())
        {
            // 在线, 转发消息
            // it->second->send(js.dump());
            it->second->send(msg);
            return;
        }
    }
    // 增加不同服务器判断
    User user = _usermodel.query(req.toid());
    if (user.getState() == "online") //在另一个服务器上
    {
        _redis.publish(req.toid(), msg);
        return;
    }

    // 不在线, 存储离线消息
    _offlineMsg.insert(req.toid(), msg);
}

// 处理添加好友业务 带msgid
void ChatService::addFriend(const TcpConnectionPtr& conn, const string& msg, Timestamp time)
{
    // int id = js["id"].get<int>();
    // int friendid = js["friendid"].get<int>();
    // 添加好友   显示好友信息 在登陆成功那里
    chatprotocol::Envelope envelope;
    envelope.ParseFromString(msg);
    const chatprotocol::AddFriendRequest& req = envelope.add_friend_request();
    _friendModel.insert(req.userid(), req.friendid());
}

// 处理创建群组业务
void ChatService::createGroup(const TcpConnectionPtr& conn, const string& msg, Timestamp time)
{
    // int uerid = js["id"].get<int>(); // 这是 哪个用户要创建群组,  不是群组id
    // string groupname = js["groupname"];
    // string groupdesc = js["groupdesc"];

    chatprotocol::Envelope envelope;
    envelope.ParseFromString(msg);
    const chatprotocol::CreateGroupRequest& req = envelope.create_group_request();


    // 存储新创建的群组信息-----此时还未添加到 数据库, 群id还未知
    Group group(-1, req.groupname(), req.groupdesc());

    if (_groupModel.createGroup(group))
    {
        // 创建群后, 存储群组创建人 信息
        _groupModel.addGroup(group.getId(), req.userid(), "creator");
        // 服务器响应 可以自行添加
    }
}

// 处理添加群组业务
void ChatService::addGroup(const TcpConnectionPtr& conn, const string& msg, Timestamp time)
{
    // int userid = js["id"].get<int>();
    // int groupid = js["groupid"].get<int>();
    chatprotocol::Envelope envelope;
    envelope.ParseFromString(msg);
    const chatprotocol::AddGroupRequest& req = envelope.add_group_request();

    // 添加群组
    _groupModel.addGroup(req.groupid(), req.userid(), "normal");
}

// 处理群组聊天业务
void ChatService::groupChat(const TcpConnectionPtr& conn, const string& msg, Timestamp time) // 3个worker线程 在完成这个函数时, 可能会同时访问 _userConnMap
{
    // int userid = js["id"].get<int>();
    // int groupid = js["groupid"].get<int>();
    chatprotocol::Envelope envelope;
    envelope.ParseFromString(msg);
    const chatprotocol::GroupChatMessage& req = envelope.group_chat_message();
    vector<int> userVec = _groupModel.queryGroupUsers(req.userid(), req.groupid()); // 群组用户id列表

    // 群组聊天, 需要将消息转发给群组中的所有用户
    lock_guard<mutex> lock(_connMutex);
    for (int id : userVec)
    {
        // 用户在线, 就直接转发
        auto it = _userConnMap.find(id);
        if (it != _userConnMap.end())
        {
            // 在线, 转发消息
            // it->second->send(js.dump());
            it->second->send(msg);
        }
        else
        {
            // 查询是否在另一台主机上
            User user = _usermodel.query(id);
            if (user.getState() == "online")
            {
                _redis.publish(id, msg);
            }
            else
            {
                // 不在线, 存储离线消息
                _offlineMsg.insert(id, msg);
            }
        }
    }
}

// 处理注销业务
void ChatService::loginout(const TcpConnectionPtr& conn, const string& msg, Timestamp time)
{
    // int userid = js["id"].get<int>();
    chatprotocol::Envelope envelope;
    envelope.ParseFromString(msg);
    const chatprotocol::LogoutRequest& req = envelope.logout_request();
    {
        lock_guard<mutex> lock(_connMutex);
        auto it = _userConnMap.find(req.id());
        if (it != _userConnMap.end())
        {
            _userConnMap.erase(it);
        }
    }

    _redis.unsubscribe(req.id());
    // 更新用户状态
    User user(req.id(), "", "", "offline");
    // user.setId(userid);
    // user.setState("offline");
    _usermodel.updateState(user); // 仅需要id和状态, 剩下的具体 由函数在数据库完成 

}

// redis 接收消息并上报 的回调
void ChatService::handleRedisSubscribeMessage(int userid, string msg)
{
    // 不需要反序列化, 客户端都做完了
    lock_guard<mutex> lock(_connMutex);
    auto it = _userConnMap.find(userid);
    if (it != _userConnMap.end())
    {
        // 在线, 转发消息
        it->second->send(msg);
        return;
    }

    // 也可能在发送时 离线了
    _offlineMsg.insert(userid, msg);
}
