#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "Utils.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>

namespace bench {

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

}

#endif
