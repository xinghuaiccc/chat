#include "client.hpp"
#include <iostream>
#include <vector>

// ---------- 辅助函数：DiscoverService (简化版，无负载均衡) ----------
// 这个函数现在只负责找到并返回“一个”可用的服务实例地址
std::string DiscoverService(Hzh::ZkClient& zk, const std::string& service_name)
{
    std::string service_path = "/ChatServices/" + service_name;
    std::vector<std::string> children;
    
    // 1. 获取该服务路径下的所有子节点
    if (!zk.GetChildren(service_path, children)) {
        // GetChildren 内部会打印错误，这里只记录更上层的信息
        std::cerr << "!!! Error: Failed to query children nodes for service '" << service_name << "'." << std::endl;
        return "";
    }
    
    // 2. 检查是否有任何实例注册了
    if (children.empty()) {
        std::cerr << "!!! Error: No instances found for service '" << service_name << "' at path " << service_path << std::endl;
        return "";
    }
    
    // 3. --- 核心简化点 ---
    //    既然我们假设每个服务只有一个实例，或者我们不关心负载均衡，
    //    那么直接取列表中的第一个节点即可。
    std::string first_node_name = children[0];
    
    // 4. 获取该节点的数据，即 IP:Port 地址
    std::string node_path = service_path + "/" + first_node_name;
    std::string address;
    if (!zk.GetData(node_path, address)) {
        std::cerr << "!!! Error: Failed to get address data for node " << node_path << std::endl;
        return "";
    }
    
    std::cout << "Discovered service '" << service_name << "' at instance '" << first_node_name << "' -> " << address << std::endl;
    return address;
}


// ---------- ChatClient 构造函数 (逻辑不变，但现在更清晰) ----------
ChatClient::ChatClient() 
{
    // 1. 连接 ZooKeeper
    if (!zk_client.Start("0.0.0.0:2181", 30000)) {
        throw std::runtime_error("Failed to connect to ZooKeeper.");
    }
    // 2. 独立地发现每个微服务
    std::string user_addr     = DiscoverService(zk_client, "UserService");
    std::string relation_addr = DiscoverService(zk_client, "Relationservice");
    std::string message_addr  = DiscoverService(zk_client, "Messageservice");

    // 3. 检查是否所有服务都已成功发现
    if (user_addr.empty() || relation_addr.empty() || message_addr.empty()) {
        throw std::runtime_error("Failed to discover all required services from ZooKeeper.");
    }
    std::cout << "Discovered all service addresses successfully." << std::endl;
    // 4. 使用各自发现的地址，创建独立的 Channel 和 Stub (逻辑不变)
    user_channel_     = grpc::CreateChannel(user_addr, grpc::InsecureChannelCredentials());
    relation_channel_ = grpc::CreateChannel(relation_addr, grpc::InsecureChannelCredentials());
    message_channel_  = grpc::CreateChannel(message_addr, grpc::InsecureChannelCredentials());

    userstub_     = Userservice::NewStub(user_channel_);
    relationstub_ = Relationservice::NewStub(relation_channel_);
    messagestub_  = Messageservice::NewStub(message_channel_);

    std::cout << "Client successfully initialized stubs for all microservices." << std::endl;
}

void ChatClient::showCurrentUserInfo()
{
    std::cout << "====================login user====================" << std::endl;
    std::cout << "current login user => id: " << current_user_.id() << " name: " << current_user_.name() << std::endl;
    if (!g_currentUserFriendsList.empty())
    {
        std::cout << "--------------------friends list--------------------" << std::endl;
        for (auto& friendUser : g_currentUserFriendsList)
        {
            std::cout << "id: " << friendUser.getId() << " name: " << friendUser.getName() << " state: " << friendUser.getState() << std::endl;
        }
    }
    else
    {
        std::cout << "current login user friends list is empty" << std::endl;
    }
    std::cout << "--------------------group list--------------------" << std::endl;
    if (!g_currentUserGroupsList.empty())
    {
        for (auto& group : g_currentUserGroupsList)
        {
            std::cout << "id: " << group.getId() << " name: " << group.getName() << " desc: " << group.getDesc() << std::endl;
            for (auto& groupUser : group.getUsers())
            {
                std::cout << "id: " << groupUser.getId() << " name: " << groupUser.getName() << " state: " << groupUser.getState() << " role: " << groupUser.getRole() << std::endl;
            }
        }
    }
    else
    {
        std::cout << "current login user group list is empty" << std::endl;
    }
    std::cout << "=====================================================" << std::endl;
}

// 实现 Login 方法
bool ChatClient::login(int id, const std::string& password)
{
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
    Status status = userstub_->login(&context, request, &response);

    // 5. 处理调用结果
    if (status.ok())
    {
        if (response.response().errnochat() == 0)
        {
            std::cout << "Login successful! Welcome, " << response.name() << std::endl;
            // 存储当前用户信息
            current_user_.set_id(response.id());
            current_user_.set_name(response.name());


            // 根据业务代码处理 1.登录成功返回 2.好友列表 3.群组列表 4.离线消息
            std::cout << "login success" << std::endl;

            // if(response["friends"].is_null())
            // 处理好友列表
            // if (response["friends"].contains("friends")) // 判断是否包含字段, 跟好点,  而不是看 是不是空
            if (response.friends_size() > 0)
            {
                // vector<string> friends = response["friends"]; // 类型是vector<string>, 不是vector<User>,  根据服务器业务,存的是js.dump() 字符串
                g_currentUserFriendsList.clear();
                for (const auto& friend_info : response.friends())
                {
                    User user;
                    user.setId(friend_info.id());
                    user.setName(friend_info.name());
                    user.setState(friend_info.state());
                    g_currentUserFriendsList.push_back(user);
                }
                for (auto& friendUser : g_currentUserFriendsList)
                {
                    std::cout << "friendid: " << friendUser.getId() << " name: " << friendUser.getName() << " state: " << friendUser.getState() << std::endl;
                }
            }
            else
            {
                std::cout << "friends list is empty" << std::endl;
            }

            // 处理群组列表
            if (response.groups_size() > 0) // 判断是否包含字段, 跟好点,  而不是看 是不是空
            {
                // vector<string> groups = response["groups"]; // 类型是vector<string>, 不是vector<User>,  根据服务器业务,存的是js.dump() 字符串
                g_currentUserGroupsList.clear();
                for (const auto& group_info : response.groups())
                {
                    Group group;
                    group.setId(group_info.id());
                    group.setName(group_info.groupname());
                    group.setDesc(group_info.groupdesc());
                    for (const auto& user_info : group_info.users())
                    {
                        GroupUser user;
                        user.setId(user_info.id());
                        user.setName(user_info.name());
                        user.setState(user_info.state());
                        user.setRole(user_info.role());
                        group.getUsers().push_back(user);
                    }
                    g_currentUserGroupsList.push_back(group);
                }
                for (auto& group : g_currentUserGroupsList)
                {
                    std::cout << "groupid: " << group.getId() << " name: " << group.getName() << " desc: " << group.getDesc() << std::endl;
                    for (auto& groupUser : group.getUsers())
                    {
                        std::cout << "group user id: " << groupUser.getId() << " name: " << groupUser.getName() << " state: " << groupUser.getState() << " role: " << groupUser.getRole() << std::endl;
                    }
                }
            }
            else
            {
                std::cout << "groups list is empty" << std::endl;
            }

            // 显示当前登录用户的基本信息---包含好友列表和群组列表
            showCurrentUserInfo();

            // // 处理离线消息-------grpc 不适合用这种方式来处理离线消息
            // if (response.offlinemsg_size() > 0) // 判断是否包含字段, 跟好点,  而不是看 是不是空
            // {
            //     // vector<string> offlinemsg = response["offlinemsg"]; // 类型是vector<string>, 不是vector<User>,  根据服务器业务,存的是js.dump() 字符串
            //     for (const std::string& msg_str : response.offlinemsg())
            //     {
            //         chatprotocol::Envelope off_env;
            //         if (off_env.ParseFromString(msg_str))
            //         {
            //             if (off_env.msgid() == chatprotocol::Envelope::ONE_CHAT_MSG)
            //             {
            //                 const auto& msg = off_env.one_chat_message();
            //                 std::cout << msg.time() << "[" << msg.fromid() << "] " << msg.name() << " said: " << msg.msg() << std::endl;
            //             }
            //             if (off_env.msgid() == chatprotocol::Envelope::GROUP_CHAT_MSG)
            //             {
            //                 const auto& msg = off_env.group_chat_message();
            //                 std::cout << "群消息-->[" << msg.groupid() << "] " << msg.time() << "[" << msg.userid() << "] " << msg.name() << " said: " << msg.msg() << std::endl;
            //             }
            //         }
            //     }
            // }
            // else
            // {
            //     std::cout << "offlinemsg list is empty" << std::endl;
            // }


            return true;
        }
        else
        {
            std::cerr << "Login failed: " << response.response().errmsg() << std::endl;
            return false;
        }
    }
    else
    {
        std::cerr << "gRPC call failed: " << status.error_message() << std::endl;
        return false;
    }
}

// 实现 Register 方法
bool ChatClient::reg(const std::string& name, const std::string& password, int* new_user_id)
{
    RegisterRequest request;
    request.set_name(name);
    request.set_password(password);

    RegisterResponse response;
    ClientContext context;

    std::cout << "Sending Register request for user " << name << "..." << std::endl;
    Status status = userstub_->reg(&context, request, &response);

    if (status.ok())
    {
        if (response.response().errnochat() == 0)
        {
            *new_user_id = response.id();
            std::cout << "Register successful! Your new user ID is: " << *new_user_id << std::endl;
            return true;
        }
        else
        {
            std::cerr << "Register failed: " << response.response().errmsg() << std::endl;
            return false;
        }
    }
    else
    {
        std::cerr << "gRPC call failed: " << status.error_message() << std::endl;
        return false;
    }
}

// 实现 Logout 方法
bool ChatClient::Logout(int user_id)
{
    LogoutRequest request;
    request.set_id(user_id);

    google::protobuf::Empty response; // 接收一个空响应
    ClientContext context;

    std::cout << "Sending Logout request for user " << user_id << "..." << std::endl;
    Status status = userstub_->Logout(&context, request, &response);

    if (status.ok())
    {
        std::cout << "Logout successful." << std::endl;
        // 停止聊天流
        this->StopChatStream();
        return true;
    }
    else
    {
        std::cerr << "gRPC call failed: " << status.error_message() << std::endl;
        return false;
    }
}




// --- 聊天流的实现 ---

void ChatClient::StartChatStream(int user_id)
{
    if (is_stream_active_.load())
    {
        std::cout << "聊天流已经启动。" << std::endl;
        return;
    }
    std::cout << "正在启动聊天流..." << std::endl;

    // 1. 创建流对象
    //    ClientContext 的生命周期必须比 stream 本身长，所以我们把它作为成员变量
    stream_ = messagestub_->ChatStream(&stream_context_);

    if (!stream_)
    {
        std::cerr << "启动聊天流失败。" << std::endl;
        return;
    }

    is_stream_active_.store(true);

    // 2. 启动一个独立的“读取线程”，专门负责接收服务器推送的消息
    reader_thread_ = std::thread(&ChatClient::ReadMessagesThread, this);
    // reader_thread_.detach(); // 分离线程，允许它独立运行

    // 3. 发送第一条认证消息
    ChatStreamMessage auth_msg;
    OneChatMessage* one_chat = auth_msg.mutable_one_chat();
    one_chat->set_fromid(user_id);
    // 第一次发送时，其他字段可以为空，服务器只关心 fromid
    stream_->Write(auth_msg);

    std::cout << "聊天流已成功建立。可以开始聊天了。" << std::endl;
}

// 发送聊天消息（由主线程调用）
void ChatClient::SendChatMessage(const ChatStreamMessage& msg)
{
    if (!is_stream_active_.load())
    {
        std::cerr << "聊天流未连接，无法发送消息。" << std::endl;
        return;
    }
    bool success = stream_->Write(msg);
    if (!success)
    {
        std::cerr << "发送消息失败，可能已与服务器断开连接。" << std::endl;
        // 在这里可以触发重连逻辑
        this->StopChatStream();
    }
}

// 停止聊天流（由主线程调用，例如注销时）
void ChatClient::StopChatStream()
{
    if (!is_stream_active_.exchange(false))
    {
        return; // 如果已经停止，则直接返回
    }
    std::cout << "正在关闭聊天流..." << std::endl;

    // 1. 客户端通过 TryCancel 来通知服务器“我要断开”
    stream_context_.TryCancel();

    // 2. （可选）向服务器发送一个写完成的信号
    // stream_->WritesDone(); 

    // 3. 等待读取线程自然结束
    if (reader_thread_.joinable())
    {
        reader_thread_.join();
    }

    // 4. (可选) 等待流的最终状态
    // Status status = stream_->Finish();

    stream_.reset(); // 释放资源
    std::cout << "聊天流已关闭。" << std::endl;
}


// 后台读取线程的入口函数
void ChatClient::ReadMessagesThread()
{
    ChatStreamMessage received_msg;

    // 阻塞等待服务器推送消息
    while (is_stream_active_.load() && stream_->Read(&received_msg))
    {
        if (received_msg.has_one_chat())
        {
            const auto& chat = received_msg.one_chat();
            std::cout << "\n[私聊] " << chat.name() << " (" << chat.fromid() << ") 说: " << chat.msg() << std::endl;
        }
        else if (received_msg.has_group_chat())
        {
            const auto& group_chat = received_msg.group_chat();
            std::cout << "\n[群聊 " << group_chat.groupid() << "] " << group_chat.name() << " 说: " << group_chat.msg() << std::endl;
        }
        std::cout << "> " << std::flush; // 打印提示符，改善交互体验
    }

    // Read() 返回 false，说明流已结束
    std::cout << "\n与服务器的连接已断开。" << std::endl;
    is_stream_active_.store(false);
}


bool ChatClient::AddFriend(int user_id, int friend_id)
{
    AddFriendRequest request;
    request.set_userid(user_id);
    request.set_friendid(friend_id);

    google::protobuf::Empty response; // 接收一个空响应
    ClientContext context;

    std::cout << "Sending AddFriend request for user " << user_id << " to add friend " << friend_id << "..." << std::endl;
    Status status = relationstub_->AddFriend(&context, request, &response);

    if (status.ok())
    {
        std::cout << "AddFriend successful." << std::endl;
        return true;
    }
    else
    {
        std::cerr << "gRPC call failed: " << status.error_message() << std::endl;
        return false;
    }
}


bool ChatClient::CreateGroup(int user_id, const std::string& group_name, const std::string& group_desc)
{
    CreateGroupRequest request;
    request.set_userid(user_id);
    request.set_groupname(group_name);
    request.set_groupdesc(group_desc);

    google::protobuf::Empty response; // 接收一个空响应
    ClientContext context;

    std::cout << "Sending CreateGroup request for user " << user_id << " to create group " << group_name << "..." << std::endl;
    Status status = relationstub_->CreateGroup(&context, request, &response);

    if (status.ok())
    {
        std::cout << "CreateGroup successful." << std::endl;
        return true;
    }
    else
    {
        std::cerr << "gRPC call failed: " << status.error_message() << std::endl;
        return false;
    }



}

bool ChatClient::AddGroup(int user_id, int group_id)
{
    AddGroupRequest request;
    request.set_userid(user_id);
    request.set_groupid(group_id);

    google::protobuf::Empty response; // 接收一个空响应
    ClientContext context;

    std::cout << "Sending AddGroup request for user " << user_id << " to join group " << group_id << "..." << std::endl;
    Status status = relationstub_->AddGroup(&context, request, &response);

    if (status.ok())
    {
        std::cout << "AddGroup successful." << std::endl;
        return true;
    }
    else
    {
        std::cerr << "gRPC call failed: " << status.error_message() << std::endl;
        return false;
    }
}

