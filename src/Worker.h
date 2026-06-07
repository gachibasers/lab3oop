#ifndef WORKER_H
#define WORKER_H

#include <thread>
#include <atomic>
#include <string>
#include "Task.h"

namespace oop {

class Worker {
public:
    Worker(int id);
    ~Worker();

    void start();
    void stop();
    bool isRunning() const { return m_running.load(); }
    int getId() const { return m_id; }

private:
    void workLoop();

    int m_id;
    std::thread m_thread;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_stop{false};
};

}

#endif
