#ifndef THREADPOOL_TPP
#define THREADPOOL_TPP

#include <stdexcept>
#include <utility>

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

inline ThreadPool::~ThreadPool() {
    shutdown();
}

inline void ThreadPool::workerLoop() {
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

inline void ThreadPool::shutdown() {
    m_stop.store(true);
    m_cv.notify_all();
    for (auto& t : m_threads) {
        if (t.joinable()) t.join();
    }
    m_threads.clear();
}

template<typename F, typename... Args>
auto ThreadPool::enqueue(F&& f, Args&&... args)
    -> std::future<std::invoke_result_t<F, Args...>> {
    using Ret = std::invoke_result_t<F, Args...>;
    auto task = std::make_shared<std::packaged_task<Ret()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );
    std::future<Ret> result = task->get_future();
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        if (m_stop.load()) throw std::runtime_error("enqueue on stopped ThreadPool");
        m_tasks.emplace([task]() { (*task)(); });
    }
    m_cv.notify_one();
    return result;
}

}

#endif
