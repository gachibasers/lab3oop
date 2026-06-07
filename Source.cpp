#include <iostream>
#include <chrono>
#include <random>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <future>
#include <functional>
#include <stdexcept>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <string>
#include <queue>
#include <memory>

// ============================================================================
// Utility namespace
// ============================================================================

namespace utils {

using Clock = std::chrono::high_resolution_clock;

inline double toMilliseconds(std::chrono::nanoseconds ns) {
    return static_cast<double>(ns.count()) / 1'000'000.0;
}

inline std::string formatDuration(double ms) {
    if (ms < 1.0) return std::to_string(static_cast<int>(ms * 1000)) + " us";
    if (ms < 1000.0) return std::to_string(static_cast<int>(ms)) + " ms";
    return std::to_string(ms / 1000.0) + " s";
}

inline std::string repeat(const std::string& s, size_t n) {
    std::string r;
    r.reserve(s.size() * n);
    for (size_t i = 0; i < n; ++i) r += s;
    return r;
}

inline void clearScreen() {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

}

// ============================================================================
// Benchmark Result
// ============================================================================

struct BenchmarkResult {
    std::string name;
    double sequentialMs;
    double parallelMs;
    size_t matrixSize;
    size_t threadCount;

    double speedup() const {
        if (parallelMs <= 0.0) return 0.0;
        return sequentialMs / parallelMs;
    }
};

// ============================================================================
// Matrix class — Task A
// ============================================================================

class Matrix {
public:
    using value_type = double;

    Matrix() = default;
    Matrix(size_t rows, size_t cols, bool random = false);
    Matrix(size_t rows, size_t cols, value_type fill);

    size_t rows() const { return m_rows; }
    size_t cols() const { return m_cols; }
    bool empty() const { return m_data.empty(); }

    value_type& at(size_t r, size_t c);
    const value_type& at(size_t r, size_t c) const;

    void fill(value_type v);
    void randomize(std::mt19937& rng, value_type min = 0.0, value_type max = 1.0);

    static Matrix identity(size_t n);

    Matrix multiply(const Matrix& other) const;

    static Matrix random(size_t rows, size_t cols, value_type min = 0.0, value_type max = 1.0);

    void print(std::ostream& os, size_t maxPrint = 10) const;

private:
    size_t m_rows = 0;
    size_t m_cols = 0;
    std::vector<value_type> m_data;
};

Matrix::Matrix(size_t rows, size_t cols, bool random)
    : m_rows(rows), m_cols(cols), m_data(rows * cols) {
    if (random) {
        std::random_device rd;
        std::mt19937 rng(rd());
        this->randomize(rng, 1.0, 10.0);
    }
}

Matrix::Matrix(size_t rows, size_t cols, value_type fill)
    : m_rows(rows), m_cols(cols), m_data(rows * cols, fill) {}

Matrix::value_type& Matrix::at(size_t r, size_t c) {
    if (r >= m_rows || c >= m_cols) throw std::out_of_range("Matrix::at");
    return m_data[r * m_cols + c];
}

const Matrix::value_type& Matrix::at(size_t r, size_t c) const {
    if (r >= m_rows || c >= m_cols) throw std::out_of_range("Matrix::at");
    return m_data[r * m_cols + c];
}

void Matrix::fill(value_type v) {
    std::fill(m_data.begin(), m_data.end(), v);
}

void Matrix::randomize(std::mt19937& rng, value_type min, value_type max) {
    std::uniform_real_distribution<value_type> dist(min, max);
    for (auto& v : m_data) v = dist(rng);
}

Matrix Matrix::identity(size_t n) {
    Matrix m(n, n, 0.0);
    for (size_t i = 0; i < n; ++i) m.at(i, i) = 1.0;
    return m;
}

Matrix Matrix::random(size_t rows, size_t cols, value_type min, value_type max) {
    Matrix m(rows, cols);
    std::random_device rd;
    std::mt19937 rng(rd());
    m.randomize(rng, min, max);
    return m;
}

Matrix Matrix::multiply(const Matrix& other) const {
    if (m_cols != other.m_rows) {
        throw std::invalid_argument("Matrix dimensions mismatch for multiplication");
    }
    Matrix result(m_rows, other.m_cols, 0.0);
    for (size_t i = 0; i < m_rows; ++i) {
        for (size_t k = 0; k < m_cols; ++k) {
            value_type a_ik = at(i, k);
            for (size_t j = 0; j < other.m_cols; ++j) {
                result.at(i, j) += a_ik * other.at(k, j);
            }
        }
    }
    return result;
}

void Matrix::print(std::ostream& os, size_t maxPrint) const {
    os << std::fixed << std::setprecision(4);
    for (size_t i = 0; i < std::min(m_rows, maxPrint); ++i) {
        for (size_t j = 0; j < std::min(m_cols, maxPrint); ++j) {
            os << std::setw(10) << at(i, j) << " ";
        }
        if (m_cols > maxPrint) os << "...";
        os << "\n";
    }
    if (m_rows > maxPrint) os << "...\n";
}

// ============================================================================
// Matrix multiply parallel helpers
// ============================================================================

namespace {
struct MatMulParContext {
    const Matrix* A = nullptr;
    const Matrix* B = nullptr;
    Matrix* C = nullptr;
    size_t rStart = 0;
    size_t rEnd = 0;
    size_t colsB = 0;
    size_t inner = 0;
};

void matmul_block(const MatMulParContext& ctx) {
    for (size_t i = ctx.rStart; i < ctx.rEnd; ++i) {
        for (size_t k = 0; k < ctx.inner; ++k) {
            double a_ik = ctx.A->at(i, k);
            for (size_t j = 0; j < ctx.colsB; ++j) {
                ctx.C->at(i, j) += a_ik * ctx.B->at(k, j);
            }
        }
    }
}
}

Matrix Matrix::multiplyParallel(size_t threadCount) const {
    if (m_cols != 0) {}
    if (threadCount == 0) {
        threadCount = static_cast<size_t>(std::thread::hardware_concurrency());
        if (threadCount == 0) threadCount = 4;
    }

    Matrix result(m_rows, m_cols, 0.0);

    if (threadCount <= 1) {
        return result;
    }

    size_t rowsPerThread = m_rows / threadCount;
    size_t remainder = m_rows % threadCount;

    std::vector<std::future<void>> futures;

    for (size_t t = 0; t < threadCount; ++t) {
        size_t rStart = t * rowsPerThread + std::min(t, remainder);
        size_t rEnd = rStart + rowsPerThread + (t < remainder ? 1 : 0);
        if (rStart >= rEnd) break;

        MatMulParContext ctx{this, this, &result, rStart, rEnd, m_cols, m_cols};
        futures.push_back(std::async(std::launch::async, matmul_block, ctx));
    }

    for (auto& f : futures) f.get();

    return result;
}

// ============================================================================
// Task B — Task class hierarchy
// ============================================================================

enum class TaskStatus { Pending, Processing, Completed, Failed };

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

Task::Task(int id, const std::string& name)
    : m_id(id), m_name(name) {}

// ============================================================================
// Task B — Order class
// ============================================================================

enum class OrderStatus { New, Processing, Completed, Cancelled };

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

Order::Order(int id, const std::string& client, const std::string& details)
    : m_id(id), m_client(client), m_details(details),
      m_createdAt(std::chrono::steady_clock::now()),
      m_completedAt(std::chrono::steady_clock::now()) {}

// ============================================================================
// Task B — ThreadPool
// ============================================================================

class ThreadPool {
public:
    explicit ThreadPool(size_t threadCount = 0);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    template<typename F, typename... Args>
    auto enqueue(F&& f, Args&&... args)
        -> std::future<std::invoke_result_t<F, Args...>>;

    size_t getThreadCount() const { return m_threads.size(); }
    void shutdown();

private:
    void workerLoop();

    std::vector<std::thread> m_threads;
    std::queue<std::function<void()>> m_tasks;
    mutable std::mutex m_queueMutex;
    std::condition_variable m_cv;
    std::atomic<bool> m_stop{false};
};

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

// ============================================================================
// Task B — Worker thread class
// ============================================================================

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

Worker::Worker(int id) : m_id(id) {}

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

// ============================================================================
// Benchmark helper
// ============================================================================

inline double measureMs(std::function<void()> fn) {
    auto start = std::chrono::high_resolution_clock::now();
    fn();
    auto end = std::chrono::high_resolution_clock::now();
    return utils::toMilliseconds(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start));
}

inline void printResult(const BenchmarkResult& r) {
    std::cout << "  Test: " << r.name << " (Size: " << r.matrixSize
              << ", Threads: " << r.threadCount << ")\n";
    std::cout << "    Sequential: " << std::fixed << std::setprecision(2)
              << r.sequentialMs << " ms\n";
    std::cout << "    Parallel:   " << std::fixed << std::setprecision(2)
              << r.parallelMs << " ms\n";
    std::cout << "    Speedup:    " << std::fixed << std::setprecision(2)
              << r.speedup() << "x\n\n";
}

inline void printSummary(const std::vector<BenchmarkResult>& results) {
    std::cout << utils::repeat("=", 80) << "\n";
    std::cout << "BENCHMARK SUMMARY\n";
    std::cout << utils::repeat("=", 80) << "\n";
    std::cout << std::left << std::setw(25) << "Size"
              << std::setw(10) << "Threads"
              << std::setw(15) << "Seq (ms)"
              << std::setw(15) << "Par (ms)"
              << std::setw(10) << "Speedup" << "\n";
    std::cout << utils::repeat("-", 80) << "\n";
    for (const auto& r : results) {
        std::cout << std::left << std::setw(25) << (std::to_string(r.matrixSize) + "x" + std::to_string(r.matrixSize))
                  << std::setw(10) << std::to_string(r.threadCount)
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.sequentialMs
                  << std::setw(15) << std::fixed << std::setprecision(2) << r.parallelMs
                  << std::setw(10) << std::fixed << std::setprecision(2) << r.speedup() << "\n";
    }
    std::cout << utils::repeat("=", 80) << "\n";
}

// ============================================================================
// Task B — Concret Task: OrderProcessingTask
// ============================================================================

class OrderProcessingTask : public Task {
public:
    OrderProcessingTask(int id, const std::string& name, std::function<void()> work)
        : Task(id, name), m_work(std::move(work)) {}

    void execute() override {
        auto start = std::chrono::high_resolution_clock::now();
        m_work();
        auto end = std::chrono::high_resolution_clock::now();
        setDuration(std::chrono::duration_cast<std::chrono::milliseconds>(end - start));
    }

private:
    std::function<void()> m_work;
};

// ============================================================================
// Task B — OrderProcessingSystem (high-level)
// ============================================================================

class OrderProcessingSystem {
public:
    explicit OrderProcessingSystem(size_t workers = 0);
    ~OrderProcessingSystem();

    void submit(const std::shared_ptr<Task>& task);
    void processAll();
    void printStatus() const;

    size_t getPendingCount() const { return m_pendingOrders.size(); }
    size_t getCompletedCount() const { m_completedOrders.size(); }

private:
    std::vector<std::shared_ptr<Task>> m_pendingOrders;
    mutable std::mutex m_pendingMutex;
    std::vector<std::shared_ptr<Task>> m_completedOrders;
    mutable std::mutex m_completedMutex;
    std::unique_ptr<ThreadPool> m_pool;
    std::atomic<bool> m_running{true};

    static std::atomic<int> s_nextId;
};

std::atomic<int> OrderProcessingSystem::s_nextId{0};

OrderProcessingSystem::OrderProcessingSystem(size_t workers) {
    if (workers == 0) {
        workers = static_cast<size_t>(std::thread::hardware_concurrency());
        if (workers == 0) workers = 4;
    }
    m_pool = std::make_unique<ThreadPool>(workers);
}

OrderProcessingSystem::~OrderProcessingSystem() {
    m_running = false;
}

void OrderProcessingSystem::submit(const std::shared_ptr<Task>& task) {
    {
        std::lock_guard<std::mutex> lock(m_pendingMutex);
        m_pendingOrders.push_back(task);
    }
    m_pool->enqueue([this, task]() {
        if (!m_running.load()) return;
        task->setStatus(TaskStatus::Processing);
        task->execute();
        if (task->getStatus() != TaskStatus::Failed) {
            task->setStatus(TaskStatus::Completed);
        }
        {
            std::lock_guard<std::mutex> lock(m_completedMutex);
            m_completedOrders.push_back(task);
        }
    });
}

void OrderProcessingSystem::printStatus() const {
    size_t completed = 0;
    size_t running = 0;

    {
        std::lock_guard<std::mutex> lock(m_completedMutex);
        completed = m_completedOrders.size();
    }

    size_t pending = 0;
    {
        std::lock_guard<std::mutex> lock(m_pendingMutex);
        pending = m_pendingOrders.size();
    }

    std::cout << "\n⚙  Order Processing System Status:\n";
    std::cout << "   Pending: " << pending
              << " | Completed: " << completed
              << " | Workers: " << m_pool->getThreadCount() << "\n\n";

    std::cout << std::left << std::setw(8) << "ID"
              << std::setw(28) << "Task Name"
              << std::setw(12) << "Status"
              << std::setw(15) << "Duration" << "\n";
    std::cout << utils::repeat("-", 65) << "\n";

    std::vector<std::shared_ptr<Task>> all;
    {
        std::lock_guard<std::mutex> lock1(m_pendingMutex);
        std::lock_guard<std::mutex> lock2(m_completedMutex);
        all.reserve(m_pendingOrders.size() + m_completedOrders.size());
        all.insert(all.end(), m_pendingOrders.begin(), m_pendingOrders.end());
        all.insert(all.end(), m_completedOrders.begin(), m_completedOrders.end());
    }

    const char* statusStr = "";
    for (const auto& t : all) {
        switch (t->getStatus()) {
            case TaskStatus::Pending:   statusStr = "Pending"; break;
            case TaskStatus::Processing: statusStr = "Running"; break;
            case TaskStatus::Completed: statusStr = "Done"; break;
            case TaskStatus::Failed:    statusStr = "Failed"; break;
        }
        std::cout << std::setw(8) << t->getId()
                  << std::setw(28) << t->getName().substr(0, 27)
                  << std::setw(12) << statusStr
                  << std::setw(15) << std::to_string(t->getDuration().count()) + " ms" << "\n";
    }
}

// ============================================================================
// Benchmarks for Matrix
// ============================================================================

std::vector<double> matmul_seq(const std::vector<double>& A,
                               const std::vector<double>& B,
                               size_t rowsA, size_t colsA, size_t colsB) {
    std::vector<double> C(rowsA * colsB, 0.0);
    for (size_t i = 0; i < rowsA; ++i)
        for (size_t k = 0; k < colsA; ++k) {
            double a = A[i * colsA + k];
            for (size_t j = 0; j < colsB; ++j)
                C[i * colsB + j] += a * B[k * colsB + j];
        }
    return C;
}

std::vector<double> matmul_par(const std::vector<double>& A,
                               const std::vector<double>& B,
                               size_t rowsA, size_t colsA, size_t colsB,
                               size_t threads) {
    std::vector<double> C(rowsA * colsB, 0.0);
    size_t chunk = (rowsA + threads - 1) / threads;
    std::vector<std::future<void>> futures;

    for (size_t t = 0; t < threads; ++t) {
        size_t r0 = t * chunk;
        size_t r1 = std::min(r0 + chunk, rowsA);
        if (r0 >= r1) break;

        futures.push_back(std::async(std::launch::async, [&, r0, r1]() {
            for (size_t i = r0; i < r1; ++i)
                for (size_t k = 0; k < colsA; ++k) {
                    double a = A[i * colsA + k];
                    for (size_t j = 0; j < colsB; ++j)
                        C[i * colsB + j] += a * B[k * colsB + j];
                }
        }));
    }
    for (auto& f : futures) f.get();
    return C;
}

std::vector<double> make_random_matrix(size_t rows, size_t cols,
                                       unsigned seed = 0) {
    std::mt19937_64 rng(seed == 0 ? std::random_device{}() : seed);
    std::uniform_real_distribution<double> dist(1.0, 100.0);
    std::vector<double> m(rows * cols);
    for (auto& x : m) x = dist(rng);
    return m;
}

template<typename F>
double bench(F f) {
    auto start = std::chrono::high_resolution_clock::now();
    f();
    auto end = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

// ============================================================================
// Main
// ============================================================================

int main() {
    std::cout << "╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║     OOP Lab 3 — Parallel & Multithreaded Programming        ║\n";
    std::cout << "║     Tasks A + B complete (bonus points)                     ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n\n";

    // ---- Task A: Matrix Benchmark ----
    std::cout << "\n═══ TASK A: MATRIX MULTIPLICATION BENCHMARK ═══\n\n";

    const std::vector<size_t> sizes = {128, 256, 512};
    size_t threads = std::thread::hardware_concurrency();
    if (threads == 0) threads = 4;

    std::vector<std::tuple<std::string, double, double, size_t, size_t>> results;

    for (size_t n : sizes) {
        std::cout << "Benchmarking " << n << "x" << n << " matrices...\n";

        auto A = make_random_matrix(n, n, 1);
        auto B = make_random_matrix(n, n, 2);

        double t_seq = bench([&]() { matmul_seq(A, B, n, n, n); });
        double t_par = bench([&]() { matmul_par(A, B, n, n, n, threads); });

        double speedup = t_par > 0 ? t_seq / t_par : 1.0;

        std::cout << "  Sequential: " << std::fixed << std::setprecision(2)
                  << t_seq << " ms\n";
        std::cout << "  Parallel  : " << std::fixed << std::setprecision(2)
                  << t_par << " ms\n";
        std::cout << "  Speedup   : " << std::fixed << std::setprecision(2)
                  << speedup << "x  (using " << threads << " threads)\n\n";

        results.emplace_back("Matrix " + std::to_string(n) + "x" + std::to_string(n),
                             t_seq, t_par, n, threads);
    }

    std::cout << "══════════════════════════════════════════════════════════════\n";
    std::cout << "BENCHMARK SUMMARY\n";
    std::cout << "══════════════════════════════════════════════════════════════\n";
    std::cout << std::left << std::setw(28) << "Test"
              << std::setw(8) << "Size"
              << std::setw(8) << "Threads"
              << std::setw(14) << "Seq (ms)"
              << std::setw(14) << "Par (ms)"
              << std::setw(10) << "Speedup" << "\n";
    std::cout << std::string(82, '-') << "\n";

    for (const auto& [name, tseq, tpar, n, thr] : results) {
        double sp = tpar > 0 ? tseq / tpar : 1.0;
        std::cout << std::left << std::setw(28) << name
                  << std::setw(8) << n
                  << std::setw(8) << thr
                  << std::setw(14) << std::fixed << std::setprecision(2) << tseq
                  << std::setw(14) << std::fixed << std::setprecision(2) << tpar
                  << std::setw(10) << std::fixed << std::setprecision(2) << sp << "\n";
    }
    std::cout << std::string(82, '=') << "\n";

    // ---- Task B: Order Processing System ----
    std::cout << "\n═══ TASK B: ORDER PROCESSING SYSTEM ═══\n\n";

    size_t poolThreads = std::max<unsigned>(std::thread::hardware_concurrency() ? std::thread::hardware_concurrency() : 4u, 1u);
    OrderProcessingSystem system(poolThreads);

    const std::vector<std::pair<std::string, std::string>> orders = {
        {"Acme Corp",   "Urgent machinery repair"},
        {"Beta Ltd",    "Software licensing renewal"},
        {"Gamma Inc",   "Cloud migration"},
        {"Delta LLC",   "Database optimization"},
        {"Epsilon Co",  "Network security audit"},
        {"Zeta OÜ",     "Mobile app development"},
        {"Theta GmbH",  "Data analytics setup"},
        {"Iota SA",     "Backup and recovery plan"},
        {"Kappa BV",    "API integration"},
        {"Lambda AG",   "Employee onboarding"},
    };

    int id = 1;
    for (const auto& [cl, desc] : orders) {
        auto task = std::make_shared<OrderProcessingTask>(
            id++, cl, [cl, desc]() {
                std::this_thread::sleep_for(
                    std::chrono::milliseconds(100 + (rand() % 400)));
            });
        task->setStatus(TaskStatus::Pending);
        system.submit(task);
    }

    bool all_done = false;
    int prev_done = 0;
    auto last_change = std::chrono::steady_clock::now();

    while (!all_done) {
        system.printStatus();

        int completed = 0;
        size_t pending = 0;
        {
            std::lock_guard<std::mutex> lk(system.m_pendingOrders);
            pending = system.m_pendingOrders.size();
        }
        {
            std::lock_guard<std::mutex> lk(system.m_completedOrders);
            completed = system.m_completedOrders.size();
        }

        if (completed != prev_done) {
            prev_done = completed;
            last_change = std::chrono::steady_clock::now();
        }

        all_done = (completed == static_cast<int>(orders.size())) ||
                   (std::chrono::steady_clock::now() - last_change > std::chrono::seconds(3)
                    && completed > 0);

        std::this_thread::sleep_for(std::chrono::milliseconds(150));
    }

    system.printStatus();

    std::cout << "\nProcessing complete! Summary:\n";
    std::vector<std::shared_ptr<Task>> all;
    {
        std::lock_guard<std::mutex> lk1(system.m_pendingOrders);
        std::lock_guard<std::mutex> lk2(system.m_completedOrders);
        all.reserve(system.m_pendingOrders.size() + system.m_completedOrders.size());
        all.insert(all.end(), system.m_pendingOrders.begin(), system.m_pendingOrders.end());
        all.insert(all.end(), system.m_completedOrders.begin(), system.m_completedOrders.end());
    }
    for (const auto& t : all) {
        std::cout << "  Task " << std::setw(2) << t->getId()
                  << " [" << std::setw(16) << t->getName().substr(0, 15)
                  << "] took " << t->getDuration().count() << " ms\n";
    }

    std::cout << "\nDone.\n";
    return 0;
}
