
#include "messageservice.hpp"
#include "commconnectpool.h"
#include "connection.h"

MessageServiceImpl::MessageServiceImpl()
{
    // 构造函数目前为空，可以在这里做一些初始化
    std::cout << "MessageServiceImpl constructed." << std::endl;
}



void MessageServiceImpl::reset()
// 服务器异常退出处理, 重置用户状态函数
{
    // std::cout << "重置用户状态开始..." << std::endl;
    // 更新所有用户的状态----把在线用户都设置为离线
    _usermodel.resetState();

    // std::cout << "重置用户状态结束!" << std::endl;
    // 关闭数据库连接池
    ConnectionPool::getConnectionPool()->Close();
}


void MessageServiceImpl::addUserSession(int user_id, const UserSession& session)
{
    std::lock_guard<std::mutex> lock(_sessions_mutex);
    _user_sessions[user_id] = session;
}

void MessageServiceImpl::removeUserSession(int user_id)
{
    std::lock_guard<std::mutex> lock(_sessions_mutex);
    _user_sessions.erase(user_id);
}

void MessageServiceImpl::sendMessageToUser(int user_id, const ChatStreamMessage& msg)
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


void MessageServiceImpl::cancelUserSession(int user_id)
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


// ChatStream 的核心实现
Status MessageServiceImpl::ChatStream(ServerContext* context, UserStream* stream)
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
