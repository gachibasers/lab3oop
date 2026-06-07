#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <atomic>
#include <future>
#include <stdexcept>
#include "Utils.h"

namespace oop {

class ThreadPool {
public:
    ThreadPool(size_t threadCount = 0);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    template<typename F, typename... Args>
    auto enqueue(F&& f, Args&&... args)
        -> std::future<std::invoke_result_t<F, Args...>>;

    size_t getThreadCount() const { return m_threads.size(); }
    size_t getQueueSize() const {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        return m_tasks.size();
    }
    void shutdown();

private:
    void workerLoop();

    std::vector<std::thread> m_threads;
    std::queue<std::function<void()>> m_tasks;
    mutable std::mutex m_queueMutex;
    std::condition_variable m_cv;
    std::atomic<bool> m_stop{false};
};

}

#include "ThreadPool.tpp"
#endif
