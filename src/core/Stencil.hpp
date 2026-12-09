#pragma once

#include <cstddef>
#include <cstdint>

#ifdef __CUDACC__
#define VOXELWAVE_HOST_DEVICE __host__ __device__
#else
#define VOXELWAVE_HOST_DEVICE
#endif

namespace voxelwave {

template <typename Real>
VOXELWAVE_HOST_DEVICE inline Real laplacian(const Real* current, std::size_t index, std::size_t width)
{
    return current[index - 1] + current[index + 1] + current[index - width]
         + current[index + width] - Real{4} * current[index];
}

template <typename Real>
VOXELWAVE_HOST_DEVICE inline Real stencilValue(const Real* previous, const Real* current,
                         std::size_t index, std::size_t width, Real rSquared)
{
    return Real{2} * current[index] - previous[index]
         + rSquared * laplacian(current, index, width);
}

template <typename Real>
inline void updateCell(const Real* previous, const Real* current, Real* next,
                       const std::uint8_t* solid, std::size_t index, std::size_t width, Real rSquared)
{
    next[index] = solid[index] ? Real{} : stencilValue(previous, current, index, width, rSquared);
}

// Call only for interior rows. The two endpoints are fixed before any neighbor reads.
template <typename Real>
inline void updateRow(const Real* previous, const Real* current, Real* next,
                      const std::uint8_t* solid, std::size_t row, std::size_t width, Real rSquared)
{
    const std::size_t start = row * width;
    const std::size_t end = start + width - 1;
    next[start] = next[end] = Real{};
    for (std::size_t index = start + 1; index < end; ++index) {
        updateCell(previous, current, next, solid, index, width, rSquared);
    }
}

enum class Traversal { Row, Column };

template <typename Real>
void updateSerial(const Real* previous, const Real* current, Real* next,
                  const std::uint8_t* solid, int height, std::size_t width, Real rSquared,
                  Traversal traversal)
{
    if (traversal == Traversal::Row) {
        for (int row = 1; row < height - 1; ++row) {
            updateRow(previous, current, next, solid, row, width, rSquared);
        }
        return;
    }
    for (int row = 1; row < height - 1; ++row) {
        const std::size_t start = row * width;
        next[start] = next[start + width - 1] = Real{};
    }
    // Same row-major storage as the baseline, but successive writes stride by one row.
    for (std::size_t column = 1; column < width - 1; ++column) {
        for (int row = 1; row < height - 1; ++row) {
            const std::size_t index = row * width + column;
            updateCell(previous, current, next, solid, index, width, rSquared);
        }
    }
}

}

#undef VOXELWAVE_HOST_DEVICE
