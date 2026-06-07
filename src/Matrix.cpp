#include "Matrix.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cmath>

namespace oop {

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

Matrix Matrix::multiplyBlock(const Matrix& a, const Matrix& b,
                               size_t rStart, size_t rEnd,
                               size_t cStart, size_t cEnd) {
    size_t inner = a.m_cols;
    Matrix result(rEnd - rStart, cEnd - cStart, 0.0);

    for (size_t i = rStart; i < rEnd; ++i) {
        for (size_t k = 0; k < inner; ++k) {
            value_type a_ik = a.at(i, k);
            for (size_t j = cStart; j < cEnd; ++j) {
                result.at(i - rStart, j - cStart) += a_ik * b.at(k, j);
            }
        }
    }

    return result;
}

Matrix Matrix::multiplyParallel(size_t threadCount) const {
    if (m_cols != 0) { /* handled by caller */ }

    size_t hwThreads = std::thread::hardware_concurrency();
    if (hwThreads == 0) hwThreads = 4;
    if (threadCount == 0 || threadCount > hwThreads) {
        threadCount = hwThreads;
    }

    Matrix result(m_rows, m_cols, 0.0);

    if (threadCount <= 1) {
        return multiply(result);
    }

    size_t rowsPerThread = m_rows / threadCount;
    size_t remainder = m_rows % threadCount;

    std::vector<std::future<Matrix>> futures;

    for (size_t t = 0; t < threadCount; ++t) {
        size_t rStart = t * rowsPerThread + std::min(t, remainder);
        size_t rEnd = rStart + rowsPerThread + (t < remainder ? 1 : 0);

        if (rStart >= rEnd) break;

        futures.push_back(
            std::async(std::launch::async,
                       [this](size_t rs, size_t re) {
                           return multiplyBlock(*this, *this, rs, re, 0, m_cols);
                       },
                       rStart, rEnd)
        );
    }

    size_t currentRow = 0;
    for (auto& f : futures) {
        Matrix block = f.get();
        for (size_t i = 0; i < block.rows(); ++i) {
            for (size_t j = 0; j < block.cols(); ++j) {
                result.at(currentRow + i, j) = block.at(i, j);
            }
        }
        currentRow += block.rows();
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

}
