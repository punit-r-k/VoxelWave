#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace voxelwave {

template <typename Real>
class FieldState {
public:
    explicit FieldState(std::size_t count)
        : previous_(count), current_(count), next_(count)
    {
    }

    const std::vector<Real>& previous() const noexcept { return previous_; }
    const std::vector<Real>& current() const noexcept { return current_; }
    const std::vector<Real>& next() const noexcept { return next_; }
    Real* previousData() noexcept { return previous_.data(); }
    Real* currentData() noexcept { return current_.data(); }
    Real* nextData() noexcept { return next_.data(); }

    void rotate() noexcept
    {
        // The stencil reads two time levels while writing the third.
        previous_.swap(current_);
        current_.swap(next_);
    }

    void reset()
    {
        std::fill(previous_.begin(), previous_.end(), Real{});
        std::fill(current_.begin(), current_.end(), Real{});
        std::fill(next_.begin(), next_.end(), Real{});
    }

private:
    std::vector<Real> previous_;
    std::vector<Real> current_;
    std::vector<Real> next_;
};

}
