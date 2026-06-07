#include "Order.h"

namespace oop {

Order::Order(int id, const std::string& client, const std::string& details)
    : m_id(id), m_client(client), m_details(details),
      m_createdAt(std::chrono::steady_clock::now()), m_completedAt(std::chrono::steady_clock::now()) {}

}
