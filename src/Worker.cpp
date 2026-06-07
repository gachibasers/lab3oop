#include "Worker.h"
#include <iostream>
#include <chrono>

namespace oop {

Worker::Worker(int id) : m_id(id) {
    m_running.store(false);
}

Worker::~Worker() {
    stop();
}

void Worker::start() {
    if (m_running.load()) return;
    m_stop.store(false);
    m_running.store(true);
    m_thread = std::thread(&Worker::workLoop, this);
}

void Worker::stop() {
    m_stop.store(true);
    if (m_thread.joinable()) {
        m_thread.join();
    }
    m_running.store(false);
}

void Worker::workLoop() {
    while (!m_stop.load()) {
        std::this_thread::yield();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

}
