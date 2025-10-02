#ifndef THREADSAFE_QUEUE_HPP
#define THREADSAFE_QUEUE_HPP

#include <queue>
#include <mutex>
#include <condition_variable>
#include <utility> // for std::move

/**
 * @brief 一个简单的、线程安全的队列实现。
 *
 * @tparam T 队列中存储的元素类型。
 */
template <typename T>
class ThreadSafeQueue {
public:
    ThreadSafeQueue() = default;
    ~ThreadSafeQueue() = default;

    // 禁止拷贝和赋值，因为队列状态（mutex, cond_var）不应被复制
    ThreadSafeQueue(const ThreadSafeQueue&) = delete;
    ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;

    /**
     * @brief 向队列中推入一个元素。
     *        这是一个线程安全的操作。
     *
     * @param value 要推入的元素。
     */
    void push(T value) {
        // 使用 std::lock_guard 自动管理锁的生命周期
        std::lock_guard<std::mutex> lock(mutex_);
        // 使用 std::move 提高效率，特别是对于复杂对象
        queue_.push(std::move(value));
        // 通知一个正在等待的线程，队列中已有新元素
        cond_.notify_one();
    }

    /**
     * @brief 从队列中弹出一个元素（阻塞式）。
     *        如果队列为空，当前线程将被阻塞，直到有新元素被推入。
     *        这是一个线程安全的操作。
     *
     * @return T 弹出的元素。
     */
    T pop() {
        // 使用 std::unique_lock，因为它需要与 condition_variable 配合使用
        std::unique_lock<std::mutex> lock(mutex_);
        // 等待条件：队列不为空。
        // wait 会原子地释放锁并阻塞线程。当被唤醒时，它会重新获取锁并检查条件。
        cond_.wait(lock, [this] { return !queue_.empty(); });
        
        // 移动元素以提高效率
        T value = std::move(queue_.front());
        queue_.pop();
        
        return value;
    }

    /**
     * @brief 尝试从队列中弹出一个元素（非阻塞式）。
     *        如果队列为空，立即返回 false。
     *        如果队列不为空，弹出元素并返回 true。
     *        这是一个线程安全的操作。
     *
     * @param value [out] 用于接收弹出元素的引用。
     * @return true 如果成功弹出一个元素。
     * @return false 如果队列为空。
     */
    bool try_pop(T& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) {
            return false;
        }
        
        value = std::move(queue_.front());
        queue_.pop();
        
        return true;
    }

    /**
     * @brief 检查队列是否为空。
     *        这是一个线程安全的操作。
     *
     * @return true 如果队列为空。
     * @return false 如果队列不为空。
     */
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

    /**
     * @brief 唤醒所有等待的线程，通常用于程序退出时。
     *        在调用此函数后，应该确保不再有线程会调用 pop()。
     */
    void notify_all() {
        cond_.notify_all();
    }

private:
    // 使用 mutable 关键字，以便在 const 成员函数 empty() 中也能锁住互斥量
    mutable std::mutex mutex_;
    std::queue<T> queue_;
    std::condition_variable cond_;
};

#endif // THREADSAFE_QUEUE_HPP