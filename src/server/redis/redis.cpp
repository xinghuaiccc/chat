#include "redis.hpp"
#include <iostream>
#include <cstring>

Redis::Redis()
    : _publish_context(nullptr), _subscribe_context(nullptr)
{}

Redis::~Redis()
{
    _is_running = false;
    // 唤醒可能阻塞的线程，让它们能退出循环
    _publish_queue.push({ -1, "" }); // 哨兵值
    _sub_unsub_queue.push({ "", -1 }); // 哨兵值

    if (_publisher_thread.joinable())
    {
        _publisher_thread.join();
    }
    if (_subscriber_thread.joinable())
    {
        _subscriber_thread.join();
    }
    // ... free contexts ...
}

// --- 异步接口 (完全不变) ---
void Redis::publish(int channel, string message)
{
    _publish_queue.push({ channel, message });
}
void Redis::subscribe(int channel)
{
    _sub_unsub_queue.push({ "SUBSCRIBE", channel });
}
void Redis::unsubscribe(int channel)
{
    _sub_unsub_queue.push({ "UNSUBSCRIBE", channel });
}
void Redis::init_notify_message_handler(function<void(int, string)> fn)
{
    this->_notify_message_handler = fn;
}

// --- 发布线程的实现 ---
void Redis::publisher_thread_proc()
{
    _publish_context = redisConnect("127.0.0.1", 6379);
    if (_publish_context == nullptr || _publish_context->err)
    {
        cerr << "Publisher thread connect error!" << endl;
        return;
    }

    cout << "Publisher thread started." << endl;
    while (_is_running)
    {
        // pop() 会阻塞，直到队列中有任务
        pair<int, string> task = _publish_queue.pop();
        if (task.first == -1) break; // 退出信号

        redisReply* reply = (redisReply*)redisCommand(_publish_context, "PUBLISH %d %s", task.first, task.second.c_str());
        if (reply != nullptr)
        {
            freeReplyObject(reply);
        }
    }
    redisFree(_publish_context);
    cout << "Publisher thread stopped." << endl;
}

// --- 订阅线程的实现 ---
void Redis::subscriber_thread_proc()
{
    _subscribe_context = redisConnect("127.0.0.1", 6379);
    if (_subscribe_context == nullptr || _subscribe_context->err)
    {
        cerr << "Subscriber thread connect error!" << endl;
        return;
    }

    cout << "Subscriber thread started." << endl;

    // 设置读取超时，避免长时间阻塞在 redisGetReply 上
    struct timeval tv;
    tv.tv_sec = 1;   // 每1秒超时一次
    tv.tv_usec = 0;
    redisSetTimeout(_subscribe_context, tv);   // 设置超时, 后续的 redisGetReply 会受此影响

    while (_is_running)
    {
        // 先处理所有待处理的 subscribe/unsubscribe 命令
        // 这里需要一个非阻塞的 pop (try_pop)
        pair<string, int> task;
        while (_sub_unsub_queue.try_pop(task))
        {
            if (task.second == -1)
            { // 退出信号
                _is_running = false;
                break;
            }
            redisAppendCommand(_subscribe_context, "%s %d", task.first.c_str(), task.second);
            int done = 0;
            while (!done)
            {
                redisBufferWrite(_subscribe_context, &done);
            }
        }
        if (!_is_running) break;

        // 然后阻塞等待接收消息
        redisReply* reply = nullptr;
        if (redisGetReply(_subscribe_context, (void**)&reply) == REDIS_OK && reply != nullptr)
        {
            if (reply->type == REDIS_REPLY_ARRAY && reply->elements == 3 && strcmp(reply->element[0]->str, "message") == 0)
            {
                if (_notify_message_handler)
                {
                    _notify_message_handler(atoi(reply->element[1]->str), reply->element[2]->str);
                }
            }
            freeReplyObject(reply);
        }
        else
        {
            // 超时或错误，继续循环
            if (reply) freeReplyObject(reply);
        }
    }
    redisFree(_subscribe_context);
    cout << "Subscriber thread stopped." << endl;
}

bool Redis::connect()
{
    _is_running = true;
    _publisher_thread = std::thread(&Redis::publisher_thread_proc, this);
    _subscriber_thread = std::thread(&Redis::subscriber_thread_proc, this);
    return true;
}