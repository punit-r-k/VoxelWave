#pragma once

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace voxelwave {

inline std::size_t checkedProduct(std::size_t left, std::size_t right)
{
    if (right != 0 && left > std::numeric_limits<std::size_t>::max() / right) {
        throw std::length_error("Grid size overflow");
    }
    return left * right;
}

inline std::size_t gridSize(int width, int height)
{
    if (width < 1 || height < 1) {
        throw std::invalid_argument("Grid dimensions must be positive");
    }
    return checkedProduct(static_cast<std::size_t>(width), static_cast<std::size_t>(height));
}

inline bool isBoundary(int x, int y, int width, int height)
{
    return x == 0 || y == 0 || x == width - 1 || y == height - 1;
}

template <typename T>
class Grid {
public:
    Grid(int width, int height)
        : width_(width), height_(height), cells_(gridSize(width, height))
    {
    }

    Grid(const Grid&) = default;
    Grid(Grid&&) noexcept = default;

    Grid& operator=(Grid replacement) noexcept
    {
        // Copy storage before replacing dimensions, even if allocation fails.
        std::swap(width_, replacement.width_);
        std::swap(height_, replacement.height_);
        cells_.swap(replacement.cells_);
        return *this;
    }

    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
    std::size_t size() const noexcept { return cells_.size(); }
    T* data() noexcept { return cells_.data(); }
    const T* data() const noexcept { return cells_.data(); }
    T& at(int x, int y) { return cells_.at(index(x, y)); }
    const T& at(int x, int y) const { return cells_.at(index(x, y)); }

private:
    std::size_t index(int x, int y) const
    {
        if (x < 0 || x >= width_ || y < 0 || y >= height_) {
            throw std::out_of_range("Grid coordinates are outside the grid");
        }
        // Neighboring x coordinates occupy adjacent elements in each row.
        return static_cast<std::size_t>(y) * width_ + x;
    }

    int width_;
    int height_;
    std::vector<T> cells_;
};

}
