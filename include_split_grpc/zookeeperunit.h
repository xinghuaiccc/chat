#pragma once

#include <zookeeper/zookeeper.h>
#include <string>
#include <vector>
#include <functional>
#include <iostream>
// 定义 ZkClient 类的命名空间，避免全局污染
namespace Hzh
{

// 定义 Watcher 事件的回调函数类型
// 参数: (事件类型, 连接状态, 节点路径, ZkClient指针)
using ZkWatcherCallback = std::function<void(int type, int state, const std::string& path, void* context)>;

class ZkClient
{
public:
    ZkClient();
    ~ZkClient();

    // 启动 ZK 连接
    // host: "ip1:port1,ip2:port2,..."
    // timeout: 会话超时时间 (毫秒)
    bool Start(const std::string& host, int timeout = 30000);

    // 在 ZK 上创建 ZNode 节点
    // path: 节点路径
    // data: 节点数据
    // flags: 节点类型 (0: 持久, ZOO_EPHEMERAL: 临时, ZOO_SEQUENCE: 序列)
    //        可以使用 | 运算符组合, e.g., ZOO_EPHEMERAL | ZOO_SEQUENCE
    // created_path (out): 如果创建的是序列节点，实际创建的路径会写到这里
    bool Create(const std::string& path, const std::string& data, int flags, std::string* created_path = nullptr);

    // 获取 znode 节点的值
    // path: 节点路径
    // data (out): 获取到的数据会写到这里
    // watch: 是否在此节点上设置一个 "数据变化" 的监视器
    bool GetData(const std::string& path, std::string& data, bool watch = false);

    // 获取指定路径下的所有子节点列表
    // path: 节点路径
    // children (out): 获取到的子节点列表会写到这里
    // watch: 是否在此节点上设置一个 "子节点列表变化" 的监视器
    bool GetChildren(const std::string& path, std::vector<std::string>& children, bool watch = false);
    
    // 检查节点是否存在
    bool Exists(const std::string& path, bool watch = false);
    
    // 设置全局的 Watcher 回调
    void SetWatcher(ZkWatcherCallback cb, void* context = nullptr);

private:
    // 全局 Watcher 函数，作为 C API 和 C++ 成员函数之间的桥梁
    static void GlobalWatcher(zhandle_t* zh, int type, int state, const char* path, void* watcherCtx);

    // zk 的客户端句柄
    zhandle_t *m_zhandle;
    // 用于 Watcher 的回调函数和上下文
    ZkWatcherCallback m_watcher_cb;
    void* m_watcher_context;
};

} // namespace Hzh