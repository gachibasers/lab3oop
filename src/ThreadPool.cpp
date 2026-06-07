#include "ThreadPool.h"
#include <stdexcept>

namespace oop {

ThreadPool::ThreadPool(size_t threadCount) {
    size_t hw = std::thread::hardware_concurrency();
    if (hw == 0) hw = 4;
    if (threadCount == 0 || threadCount > hw) threadCount = hw;
    m_threads.reserve(threadCount);
    for (size_t i = 0; i < threadCount; ++i) {
        m_threads.emplace_back(&ThreadPool::workerLoop, this);
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

void ThreadPool::workerLoop() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(m_queueMutex);
            m_cv.wait(lock, [this] { return m_stop.load() || !m_tasks.empty(); });
            if (m_stop.load() && m_tasks.empty()) break;
            task = std::move(m_tasks.front());
            m_tasks.pop();
        }
        task();
    }
}

void ThreadPool::shutdown() {
    m_stop.store(true);
    m_cv.notify_all();
    for (auto& t : m_threads) {
        if (t.joinable()) t.join();
    }
    m_threads.clear();
}

}
