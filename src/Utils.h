#ifndef UTILS_H
#define UTILS_H

#include <chrono>
#include <string>
#include <functional>

namespace utils {

using Clock = std::chrono::high_resolution_clock;
using TimeUnit = std::chrono::milliseconds;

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

}

#endif
