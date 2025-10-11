#include "zookeeperunit.h" // 假设头文件名是 ZkClient.hpp
#include <semaphore.h>
namespace Hzh
{


// 全局 Watcher 的实现
void ZkClient::GlobalWatcher(zhandle_t *zh, int type, int state, const char *path, void *watcherCtx)
{
    ZkClient* client = static_cast<ZkClient*>(watcherCtx);

    // --- 处理连接状态事件 ---
    if (type == ZOO_SESSION_EVENT)
    {
        if (state == ZOO_CONNECTED_STATE)
        {
            // 连接成功，获取与句柄关联的信号量
            sem_t *sem = (sem_t*)zoo_get_context(zh);
            if (sem) {
                sem_post(sem); // 唤醒正在等待连接的线程
            }
        }
    }
    // ai-错误1
    // // --- 将其他 Watcher 事件转发给 C++ 回调 ---
    // if (client && client->m_watcher_cb)
    // {
    //     client->m_watcher_cb(type, state, path ? std::string(path) : "", client->m_watcher_context);
    // }
}

ZkClient::ZkClient() : m_zhandle(nullptr), m_watcher_context(nullptr) {}

ZkClient::~ZkClient()
{
    if (m_zhandle != nullptr)
    {
        zookeeper_close(m_zhandle);
    }
}

bool ZkClient::Start(const std::string& host, int timeout)
{
    // zookeeper_init 是异步的，它会立即返回
    // watcherCtx (最后一个参数) 传入 this 指针，以便在全局回调中能识别是哪个 ZkClient 实例
    // ai-错误2
    // m_zhandle = zookeeper_init(host.c_str(), GlobalWatcher, timeout, nullptr, this, 0);    
    m_zhandle = zookeeper_init(host.c_str(), GlobalWatcher, timeout, nullptr, nullptr, 0);    
    if (m_zhandle == nullptr)
    {
        std::cerr << "zookeeper_init error!" << std::endl;
        return false;
    }

    // sem_t* sem= new sem_t;
    // sem_init(sem, 0, 0);
    // zoo_set_context(m_zhandle, sem); // 将信号量的地址与句柄关联

    // // 设置一个超时等待，防止永久阻塞
    // struct timespec ts;
    // clock_gettime(CLOCK_REALTIME, &ts);
    // ts.tv_sec += 5; // 5 秒超时

    // // 阻塞等待，直到 GlobalWatcher 中连接成功后调用 sem_post
    // if (sem_timedwait(sem, &ts) != 0) {
    //     std::cerr << "zookeeper_init timeout!" << std::endl;
    //     delete sem;
    //     return false;
    // }
    // sem_destroy(sem);
    // delete sem;

    // std::cout << "zookeeper_init success!" << std::endl;
    // return true;
    // ai-错误3
    sem_t sem;
    sem_init(&sem, 0, 0);
    zoo_set_context(m_zhandle, &sem); // 将信号量的地址与句柄关联
    sem_wait(&sem);  // 等待信号量 阻塞
    std::cout << "zookeeper_init success!" << std::endl;

    return true;
}

void ZkClient::SetWatcher(ZkWatcherCallback cb, void* context) {
    m_watcher_cb = cb;
    m_watcher_context = context;
}


bool ZkClient::Create(const std::string& path, const std::string& data, int flags, std::string* created_path)
{
    // 先检查父节点是否存在，如果不存在则递归创建 (可选，但很实用)
    // ...
    // --- 1. 检查父路径是否存在 ---
    size_t pos = path.find_last_of('/');
    if (pos != std::string::npos) {
        std::string parent_path = path.substr(0, pos);
        // 如果父路径不为空且不存在，则递归创建
        if (!parent_path.empty() && !this->Exists(parent_path)) {
            // 注意：递归创建的父路径必须是永久节点 (flags=0)
            this->Create(parent_path, "", 0); 
        }
    }

    char path_buffer[256];
    int buffer_len = sizeof(path_buffer);
    
    int rc = zoo_create(m_zhandle, path.c_str(), data.c_str(), data.size(),
                        &ZOO_OPEN_ACL_UNSAFE, flags, path_buffer, buffer_len);

    if (rc == ZOK) {
        if (created_path != nullptr) {
            *created_path = path_buffer;
        }
        std::cout << "Created znode successfully: " << (created_path ? *created_path : path) << std::endl;
        return true;
    }
    
    // 如果节点已存在，并且我们不是在创建序列节点，那么也不算失败
    if (rc == ZNODEEXISTS && !(flags & ZOO_SEQUENCE)) {
        return true;
    }

    std::cerr << "Failed to create znode " << path << ", error: " << zerror(rc) << std::endl;
    return false;
}

bool ZkClient::GetData(const std::string& path, std::string& data, bool watch)
{
    int buffer_len = 1024; // 初始猜测大小
    std::vector<char> buffer(buffer_len);
    struct Stat stat;

    // ZK C API 的 bufferlen 是输入输出参数
    int rc = zoo_get(m_zhandle, path.c_str(), watch, buffer.data(), &buffer_len, &stat);

    if (rc == ZOK) {
        // 如果 zoo_get 成功，buffer_len 会被更新为实际的数据长度
        data.assign(buffer.data(), buffer_len);
        return true;
    }
    
    std::cerr << "Failed to get data for " << path << ", error: " << zerror(rc) << std::endl;
    return false;
}

bool ZkClient::GetChildren(const std::string& path, std::vector<std::string>& children, bool watch)
{
    String_vector children_vec;
    int rc = zoo_get_children(m_zhandle, path.c_str(), watch, &children_vec);
    if (rc != ZOK) {
        std::cerr << "Failed to get children for " << path << ", error: " << zerror(rc) << std::endl;
        return false;
    }
    children.clear();
    for (int i = 0; i < children_vec.count; ++i) {
        children.push_back(children_vec.data[i]);
    }
    return true;
}

bool ZkClient::Exists(const std::string& path, bool watch) {
    int rc = zoo_exists(m_zhandle, path.c_str(), watch, nullptr);
    return rc == ZOK;
}

} // namespace Hzh