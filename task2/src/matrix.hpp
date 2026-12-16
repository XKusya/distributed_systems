#pragma once

#include <cstddef>
#include <vector>

class Matrix
{
    // у векторов есть проблема с тем, что если сделать вложенный вектор,
    // то i-ая строка-вектор необязательно будет идти перед i + 1
    // поэтому, чтобы всё же использовать вектор, легче просто перегрузить []
public:
    Matrix() = default;

    Matrix(int rows, int cols)
    {
        resize(rows, cols);
    }

    void
    resize(int rows, int cols)
    {
        _data.assign(static_cast<std::size_t>(rows) * cols, 0.0);
        _rows = rows;
        _cols = cols;
    }

    double *
    operator[](int i)
    {
        return _data.data() + static_cast<std::size_t>(i) * _cols;
    }

    const double *
    operator[](int i) const
    {
        return _data.data() + static_cast<std::size_t>(i) * _cols;
    }

    int
    rows() const
    {
        return _rows;
    }
    int
    cols() const
    {
        return _cols;
    }
private:
    int _rows = 0;
    int _cols = 0;
    std::vector<double> _data;
};
