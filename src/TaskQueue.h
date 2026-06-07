#ifndef TASKQUEUE_H
#define TASKQUEUE_H

#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

namespace oop {

template<typename T>
class TaskQueue {
public:
    TaskQueue() = default;
    void push(T item);
    std::optional<T> pop();
    bool empty() const;
    size_t size() const;
    void notifyAll();

private:
    mutable std::mutex m_mutex;
    std::condition_variable m_cv;
    std::queue<T> m_queue;
    bool m_done = false;
};

}

#include "TaskQueue.tpp"
#endif
