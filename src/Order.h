#ifndef ORDER_H
#define ORDER_H

#include <string>
#include <chrono>
#include <atomic>

namespace oop {

enum class OrderStatus {
    New,
    Processing,
    Completed,
    Cancelled
};

class Order {
public:
    Order(int id, const std::string& client, const std::string& details);

    int getId() const { return m_id; }
    const std::string& getClient() const { return m_client; }
    const std::string& getDetails() const { return m_details; }
    OrderStatus getStatus() const { return static_cast<OrderStatus>(m_status.load()); }
    void setStatus(OrderStatus s) { m_status.store(static_cast<int>(s)); }

    std::chrono::steady_clock::time_point getCreatedAt() const { return m_createdAt; }
    std::chrono::steady_clock::time_point getCompletedAt() const { return m_completedAt; }
    void setCompletedAt(std::chrono::steady_clock::time_point t) { m_completedAt = t; }

    std::chrono::milliseconds getProcessingTime() const {
        if (getStatus() != OrderStatus::Completed) return std::chrono::milliseconds(0);
        return std::chrono::duration_cast<std::chrono::milliseconds>(m_completedAt - m_createdAt);
    }

private:
    int m_id;
    std::string m_client;
    std::string m_details;
    std::atomic<int> m_status{static_cast<int>(OrderStatus::New)};
    std::chrono::steady_clock::time_point m_createdAt;
    std::chrono::steady_clock::time_point m_completedAt;
};

}

#endif
