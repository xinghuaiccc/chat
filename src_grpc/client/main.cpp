#include <iostream>
#include <string>
#include <limits>
#include "client.hpp"
#include <unordered_map>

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

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Command invalid. Example: ./bin/Chatclient 127.0.0.1 6000" << std::endl;
        return -1;
    }
    std::string target_address = std::string(argv[1]) + ":" + std::string(argv[2]);

    // 创建客户端实例
    g_client = std::make_unique<ChatClient>(target_address);

    for (;;) {
        if (g_is_logged_in) {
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
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');   // 清除输入缓冲区

        switch (choice) {
            case 1: { // Login
                int id;
                std::string password;
                std::cout << "User ID: ";
                std::cin >> id;
                std::cout << "Password: ";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::getline(std::cin, password);    // 读取整行密码，允许空格

                if (g_client->login(id, password)) {
                    g_is_logged_in = true;
                    // TODO: 登录成功后，启动聊天流
                    // g_client->StartChatStream(id);
                }
                break;
            }
            case 2: { // Register
                std::string name, password;
                std::cout << "User Name: ";
                std::getline(std::cin, name);
                std::cout << "Password: ";
                std::getline(std::cin, password);
                
                int new_id;
                g_client->reg(name, password, &new_id);
                break;
            }
            case 3: { // Exit
                std::cout << "Exiting..." << std::endl;
                // 如果已登录，先注销
                if (g_is_logged_in) {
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

// 主菜单函数实现
void mainMenu() {
    std::cout << "\n--- Main Menu (Logged In) ---" << std::endl;
    std::cout << "Commands: chat, addfriend, creategroup, addgroup, logout" << std::endl;

    while (g_is_logged_in) {
        std::cout << "> ";
        std::string command_line;
        std::getline(std::cin, command_line);

        // TODO: 解析命令并调用 g_client 的相应方法
        // 例如: if (command == "logout") { ... }

        if (command_line == "logout") {
            g_client->Logout(g_client->GetCurrentUser().id());
            g_is_logged_in = false;
        } else {
            std::cout << "Command '" << command_line << "' not implemented yet." << std::endl;
        }
    }
}