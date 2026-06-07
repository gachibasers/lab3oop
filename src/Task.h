#ifndef TASK_H
#define TASK_H

#include <string>
#include <chrono>
#include <atomic>
#include <memory>

namespace oop {

enum class TaskStatus {
    Pending,
    Running,
    Completed,
    Failed
};

class Task {
public:
    Task(int id, const std::string& name);
    virtual ~Task() = default;

    virtual void execute() = 0;

    int getId() const { return m_id; }
    const std::string& getName() const { return m_name; }
    TaskStatus getStatus() const { return static_cast<TaskStatus>(m_status.load()); }
    void setStatus(TaskStatus s) { m_status.store(static_cast<int>(s)); }
    bool isDone() const { return getStatus() == TaskStatus::Completed || getStatus() == TaskStatus::Failed; }

    std::chrono::milliseconds getDuration() const { return m_duration; }
    void setDuration(std::chrono::milliseconds d) { m_duration = d; }

private:
    int m_id;
    std::string m_name;
    std::atomic<int> m_status{static_cast<int>(TaskStatus::Pending)};
    std::chrono::milliseconds m_duration{0};
};

}

#endif
