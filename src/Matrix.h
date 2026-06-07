#ifndef MATRIX_H
#define MATRIX_H

#include <vector>
#include <cstddef>
#include <stdexcept>
#include <random>
#include <functional>
#include <thread>
#include <future>
#include "Utils.h"

namespace oop {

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
    Matrix multiplyParallel(size_t threadCount) const;

    static Matrix random(size_t rows, size_t cols, value_type min = 0.0, value_type max = 1.0);

    void print(std::ostream& os, size_t maxPrint = 10) const;

private:
    static Matrix multiplyBlock(const Matrix& a, const Matrix& b,
                                size_t rStart, size_t rEnd,
                                size_t cStart, size_t cEnd);

    size_t m_rows = 0;
    size_t m_cols = 0;
    std::vector<value_type> m_data;
};

}

#endif
