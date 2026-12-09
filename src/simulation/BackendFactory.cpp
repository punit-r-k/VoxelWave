#include "simulation/BackendFactory.hpp"

#include "simulation/SerialBackend.hpp"

#ifdef VOXELWAVE_HAS_OPENMP
#include "simulation/OpenMPBackend.hpp"
#endif

#ifdef VOXELWAVE_HAS_CUDA
#include "simulation/CudaBackend.hpp"
#endif

#include <stdexcept>
#include <string>

namespace voxelwave {

std::unique_ptr<IBackend> makeBackend(std::string_view name, int threads, int blockX, int blockY)
{
    if (name != "omp" && threads != 0) {
        throw std::invalid_argument("Requested thread count requires the omp backend");
    }
    if (name != "cuda" && (blockX != 16 || blockY != 16)) {
        throw std::invalid_argument("Block size requires the cuda backend");
    }
    if (name == "serial") {
        return std::make_unique<SerialBackend>();
    }
#ifdef VOXELWAVE_HAS_OPENMP
    if (name == "omp") {
        return std::make_unique<OpenMPBackend>(threads);
    }
#endif
#ifdef VOXELWAVE_HAS_CUDA
    if (name == "cuda") {
        return std::make_unique<CudaBackend>(blockX, blockY);
    }
#endif
    throw std::invalid_argument("Backend unavailable: " + std::string(name));
}
std::vector<std::string_view> availableBackends()
{
    std::vector<std::string_view> names{"serial"};
#ifdef VOXELWAVE_HAS_OPENMP
    names.push_back("omp");
#endif
#ifdef VOXELWAVE_HAS_CUDA
    try {
        std::string reason;
        if (cudaDeviceAvailable(reason)) {
            names.push_back("cuda");
        }
    } catch (const std::runtime_error&) {
        // The GUI only offers available backends. Explicit CLI requests report the runtime error.
    }
#endif
    return names;
}

}
