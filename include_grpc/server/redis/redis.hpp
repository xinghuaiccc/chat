#ifndef REDIS_H
#define REDIS_H

#include <hiredis/hiredis.h>
#include <thread>
#include <functional>
#include <string>
#include "thread_safe_queue.hpp"

using namespace std;

class Redis
{
public:
    Redis();
    ~Redis();

    bool connect();

    // --- 异步任务接口 ---
    void publish(int channel, string message);
    void subscribe(int channel);
    void unsubscribe(int channel);

    void init_notify_message_handler(function<void(int, string)> fn);

private:
    // --- 线程独占资源 ---
    redisContext *_publish_context;
    redisContext *_subscribe_context;
    function<void(int, string)> _notify_message_handler;

    // --- 各自的任务队列 ---
    ThreadSafeQueue<pair<int, string>> _publish_queue;
    ThreadSafeQueue<pair<string, int>> _sub_unsub_queue;

    // --- 专用的发布和订阅线程 ---
    void publisher_thread_proc();
    void subscriber_thread_proc();

    std::thread _publisher_thread;
    std::thread _subscriber_thread;
    bool _is_running = false;
};

#endif