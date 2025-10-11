#include <iostream>
#include <string>
#include <limits>
#include "client.hpp"
#include <unordered_map>
#include "config.hpp"
#include <map>

// 全局的客户端对象
std::unique_ptr<ChatClient> g_client;
bool g_is_logged_in = false;

std::unordered_map<std::string, std::string> commandList = {
    {"help", "显示所有支持的命令, 格式help"},
    {"chat", "一对一聊天, 格式chat:friend:msg"},
    {"addfriend", "添加好友, 格式addfriend:friendid"},
    {"creategroup", "创建群组, 格式creategroup:groupname:groupdesc"},
    {"addgroup", "添加群组, 格式addgroup:groupid"},
    {"groupchat", "群组聊天, 格式groupchat:groupid:msg"},
    {"loginout/quit", "退出系统/注销, 格式quit"} };

// 声明主菜单函数
void mainMenu();

int main(int argc, char** argv)
{
    // if (argc < 3)
    // {
    //     std::cerr << "Command invalid. Example: ./bin/Chatclient 127.0.0.1 6000" << std::endl;
    //     return -1;
    // }
    // std::string target_address = std::string(argv[1]) + ":" + std::string(argv[2]);

    // // 创建客户端实例
    // g_client = std::make_unique<ChatClient>(target_address);


    // zooker
     // 1. 加载配置文件
    // Config config;
    // config.Load("server.conf"); 

    // // 2. 从配置中读取服务地址
    // std::map<std::string, std::string> service_addrs;
    // service_addrs["user"] = config.Get("user_service_addr");
    // service_addrs["relation"] = config.Get("relation_service_addr");
    // service_addrs["message"] = config.Get("message_service_addr");
    
    // // 检查地址是否都已加载
    // if (service_addrs["user"].empty() || service_addrs["relation"].empty() || service_addrs["message"].empty()) {
    //     std::cerr << "Failed to load all service addresses from config file." << std::endl;
    //     return -1;
    // }

    // // 3. 将地址 map 传递给 ChatClient 的构造函数
    // try {
    //     g_client = std::make_unique<ChatClient>(service_addrs);
    // } catch (const std::exception& e) {
    //     std::cerr << "Client initialization failed: " << e.what() << std::endl;
    //     return -1;
    // }

    try {
        g_client = std::make_unique<ChatClient>();
    } catch (const std::exception& e) {
        std::cerr << "Client initialization failed: " << e.what() << std::endl;
        return -1;
    }
    

    for (;;)
    {
        if (g_is_logged_in)
        {
            // 如果已登录，进入主聊天菜单
            mainMenu();
        }

        std::cout << "========================================" << std::endl;
        std::cout << "1. Login" << std::endl;
        std::cout << "2. Register" << std::endl;
        std::cout << "3. Exit" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "Please input your choice: ";

        int choice;
        std::cin >> choice;
        std::cin.clear();  // 清除错误标志   -----  必须清除, 否则输入非整数会死循环
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');   // 清除输入缓冲区


        switch (choice)
        {
        case 1:
        { // Login
            int id;
            std::string password;
            std::cout << "User ID: ";
            std::cin >> id;
            std::cout << "Password: ";
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::getline(std::cin, password);    // 读取整行密码，允许空格

            if (g_client->login(id, password))
            {
                g_is_logged_in = true;

                // --- 关键步骤：立即启动聊天流 ---
                std::cout << "Login successful. Initializing real-time chat stream..." << std::endl;
                g_client->StartChatStream(id);
            }
            break;
        }
        case 2:
        { // Register
            std::string name, password;
            std::cout << "User Name: ";
            std::getline(std::cin, name);
            std::cout << "Password: ";
            std::getline(std::cin, password);

            int new_id;
            g_client->reg(name, password, &new_id);
            break;
        }
        case 3:
        { // Exit
            std::cout << "Exiting..." << std::endl;
            // 如果已登录，先注销
            if (g_is_logged_in)
            {
                g_client->Logout(g_client->GetCurrentUser().id());
            }
            return 0;
        }
        default:
            std::cerr << "Invalid choice." << std::endl;
            break;
        }
    }
    return 0;
}

// // 主菜单函数实现
// void mainMenu()
// {
//     std::cout << "\n--- Main Menu (Logged In) ---" << std::endl;
//     std::cout << "Commands: chat, addfriend, creategroup, addgroup, logout" << std::endl;

//     while (g_is_logged_in)
//     {
//         std::cout << ">>>>>>>";
//         std::string command_line;
//         std::getline(std::cin, command_line);

//         // TODO: 解析命令并调用 g_client 的相应方法
//         // 例如: if (command == "logout") { ... }

//         if (command_line == "logout")
//         {
//             g_client->Logout(g_client->GetCurrentUser().id());
//             g_is_logged_in = false;
//         }
//         else
//         {
//             std::cout << "Command '" << command_line << "' not implemented yet." << std::endl;
//         }
//     }
// }

// 主菜单函数实现
void mainMenu()
{
    std::cout << "\n--- Main Menu (Logged In as user " << g_client->GetCurrentUser().id() << ") ---" << std::endl;
    // 打印帮助信息
    for (const auto& cmd : commandList)
    {
        std::cout << "  " << cmd.first << " : " << cmd.second << std::endl;
    }
    std::cout << "------------------------------------------" << std::endl;

    while (g_is_logged_in)
    {
        std::cout << "> ";
        std::string command_line;
        if (!std::getline(std::cin, command_line) || command_line.empty())
        {
            continue; // 处理空输入或输入错误
        }

        // --- 开始解析命令 ---
        std::string command;
        std::string args;
        size_t idx = command_line.find(":");

        if (idx == std::string::npos)
        {
            command = command_line;
        }
        else
        {
            command = command_line.substr(0, idx);
            args = command_line.substr(idx + 1);
        }

        // --- 将命令映射到 g_client 的方法调用 ---
        if (command == "help")
        {
            for (const auto& cmd : commandList)
            {
                std::cout << "  " << cmd.first << " : " << cmd.second << std::endl;
            }
        }
        else if (command == "chat")
        {
            size_t sep = args.find(":");
            if (sep == std::string::npos)
            {
                std::cerr << "Invalid chat format. Use: chat:friend_id:message" << std::endl;
                continue;
            }
            try
            {
                int friend_id = std::stoi(args.substr(0, sep));
                std::string message = args.substr(sep + 1);

                // 准备要发送的消息
                ChatStreamMessage msg;
                OneChatMessage* one_chat = msg.mutable_one_chat();
                one_chat->set_fromid(g_client->GetCurrentUser().id());
                one_chat->set_name(g_client->GetCurrentUser().name());
                one_chat->set_toid(friend_id);
                one_chat->set_msg(message);
                // one_chat->set_time(...); // 时间戳可以在客户端或服务器端生成

                g_client->SendChatMessage(msg);
            }
            catch (const std::invalid_argument& e)
            {
                std::cerr << "Invalid friend ID." << std::endl;
            }

        }
        else if (command == "addfriend")
        {
            try
            {
                int friend_id = std::stoi(args);
                g_client->AddFriend(g_client->GetCurrentUser().id(), friend_id);
            }
            catch (const std::invalid_argument& e)
            {
                std::cerr << "Invalid friend ID." << std::endl;
            }
        }
        else if (command == "creategroup")
        {
            size_t sep = args.find(":");
            if (sep == std::string::npos)
            {
                std::cerr << "Invalid creategroup format. Use: creategroup:group_name:group_desc" << std::endl;
                continue;
            }
            std::string group_name = args.substr(0, sep);
            std::string group_desc = args.substr(sep + 1);
            g_client->CreateGroup(g_client->GetCurrentUser().id(), group_name, group_desc);

        }
        else if (command == "addgroup")
        {
            try
            {
                int group_id = std::stoi(args);
                g_client->AddGroup(g_client->GetCurrentUser().id(), group_id);
            }
            catch (const std::invalid_argument& e)
            {
                std::cerr << "Invalid group ID." << std::endl;
            }
        }

        else if (command == "groupchat")
        {
            size_t sep = args.find(":");
            if (sep == std::string::npos)
            {
                std::cerr << "Invalid groupchat format. Use: groupchat:group_id:message" << std::endl;
                continue;
            }
            try
            {
                int group_id = std::stoi(args.substr(0, sep));
                std::string message = args.substr(sep + 1);

                ChatStreamMessage msg;
                GroupChatMessage* group_chat = msg.mutable_group_chat();
                group_chat->set_userid(g_client->GetCurrentUser().id());
                group_chat->set_name(g_client->GetCurrentUser().name());
                group_chat->set_groupid(group_id);
                group_chat->set_msg(message);

                g_client->SendChatMessage(msg);
            }
            catch (const std::invalid_argument& e)
            {
                std::cerr << "Invalid group ID." << std::endl;
            }
        }
        else if (command == "logout" || command == "quit")
        {
            g_client->Logout(g_client->GetCurrentUser().id());
            g_is_logged_in = false; // 这会使 while 循环退出
        }
        else
        {
            std::cerr << "Unknown command: '" << command << "'. Type 'help' for a list of commands." << std::endl;
        }
    }
}



