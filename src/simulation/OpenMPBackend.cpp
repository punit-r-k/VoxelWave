#include "simulation/OpenMPBackend.hpp"

#include "core/Stencil.hpp"

#include <omp.h>

#include <algorithm>
#include <stdexcept>

namespace voxelwave {

OpenMPBackend::OpenMPBackend(int threads)
    : requestedThreads_(threads == 0 ? std::clamp(omp_get_max_threads(), 1, 256) : threads)
{
    if (requestedThreads_ < 1 || requestedThreads_ > 256) {
        throw std::invalid_argument("OpenMP thread count must be in [1,256]");
    }
    // Report a real team before the first step, including for zero-step runs.
    #pragma omp parallel num_threads(requestedThreads_)
    {
        #pragma omp master
        actualThreads_ = omp_get_num_threads();
    }
}

void OpenMPBackend::updateInterior(const float* previous, const float* current, float* next,
                                   const std::uint8_t* solid, int height, std::size_t width, float rSquared)
{
    // Static row chunks preserve contiguous access. Adjacent chunks can share a cache line.
    #pragma omp parallel for schedule(static) num_threads(requestedThreads_)
    for (int row = 1; row < height - 1; ++row) {
        if (row == 1) {
            actualThreads_ = omp_get_num_threads();
        }
        updateRow(previous, current, next, solid, row, width, rSquared);
    }
    // The implicit barrier completes every row before the caller injects sources and rotates.
}

}
