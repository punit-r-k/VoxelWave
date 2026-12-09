#include "simulation/CudaBackend.hpp"

#include "core/Scene.hpp"
#include "core/Stencil.hpp"
#include "simulation/BackendFields.hpp"

#include <cuda_runtime.h>

#include <cmath>
#include <utility>

namespace voxelwave {
namespace {

dim3 gridShape(const SimulationConfig& config, unsigned blockWidth, unsigned blockHeight)
{
    return {(static_cast<unsigned>(config.width) - 1) / blockWidth + 1,
            (static_cast<unsigned>(config.height) - 1) / blockHeight + 1};
}

struct SourceBatch {
    SourceIncrement increments[maxSourceTaps];
    unsigned count;
};

__global__ void updateField(const float* previous, const float* current, float* next,
                            const std::uint8_t* solid, unsigned width, unsigned height, float rSquared)
{
    // Adjacent thread x coordinates read adjacent row-major cells.
    const unsigned x = blockIdx.x * blockDim.x + threadIdx.x;
    const unsigned y = blockIdx.y * blockDim.y + threadIdx.y;
    if (x >= width || y >= height) {
        return;
    }
    const auto index = static_cast<std::size_t>(y) * width + x;
    // Check edges before evaluating the stencil's neighbor reads.
    if (x == 0 || x == width - 1 || y == 0 || y == height - 1 || solid[index]) {
        next[index] = 0.0f;
        return;
    }
    next[index] = stencilValue(previous, current, index, width, rSquared);
}

__global__ void injectSources(float* next, SourceBatch batch)
{
    const unsigned index = threadIdx.x;
    if (index < batch.count) {
        const auto source = batch.increments[index];
        next[source.cellIndex] += source.value;
    }
}

}

bool cudaDeviceAvailable(std::string& reason)
{
    int count = 0;
    const auto result = cudaGetDeviceCount(&count);
    if (result == cudaErrorNoDevice || result == cudaErrorInsufficientDriver ||
        result == cudaErrorSystemDriverMismatch || (result == cudaSuccess && count == 0)) {
        reason = result == cudaSuccess ? "no CUDA device detected" : cudaGetErrorString(result);
        return false;
    }
    cudaCheck(result, "cudaGetDeviceCount");
    reason.clear();
    return true;
}

CudaBackend::CudaBackend(int blockX, int blockY)
    : blockWidth_(blockX), blockHeight_(blockY)
{
    if (blockX < 1 || blockY < 1 || blockX > 1024 || blockY > 1024 || blockX * blockY > 1024) {
        throw std::invalid_argument("CUDA block dimensions must be positive with at most 1024 threads");
    }
    std::string reason;
    if (!cudaDeviceAvailable(reason)) {
        throw std::runtime_error("CUDA backend unavailable: " + reason);
    }
    int deviceId = 0;
    cudaCheck(cudaGetDevice(&deviceId), "cudaGetDevice");
    cudaCheck(cudaGetDeviceProperties(&device_, deviceId), "cudaGetDeviceProperties");
    if (blockX > device_.maxThreadsDim[0] || blockY > device_.maxThreadsDim[1] ||
        blockX * blockY > device_.maxThreadsPerBlock) {
        throw std::invalid_argument("CUDA block shape exceeds device limits");
    }
    cudaCheck(cudaStreamCreateWithFlags(&stream_, cudaStreamNonBlocking), "cudaStreamCreateWithFlags");
}

CudaBackend::~CudaBackend()
{
    (void)cudaStreamSynchronize(stream_);
    if (stop_) {
        (void)cudaEventDestroy(stop_);
    }
    if (start_) {
        (void)cudaEventDestroy(start_);
    }
    (void)cudaStreamDestroy(stream_);
}

void CudaBackend::initialize(const SimulationConfig& config, const std::vector<std::uint8_t>& solid,
                             const std::vector<float>& previous, const std::vector<float>& current)
{
    validateFieldShape(config, solid, previous, current);
    const auto grid = gridShape(config, blockWidth_, blockHeight_);
    if (grid.x > static_cast<unsigned>(device_.maxGridSize[0]) ||
        grid.y > static_cast<unsigned>(device_.maxGridSize[1])) {
        throw std::invalid_argument("CUDA grid exceeds device launch limits");
    }
    synchronize();
    const auto count = config.cellCount();
    auto mask = solid;
    std::vector<float> maskedPrevious(count), maskedCurrent(count);
    maskInitialFields(config, mask, previous, current, maskedPrevious.data(), maskedCurrent.data());
    DeviceBuffer<std::uint8_t> deviceMask(count);
    DeviceBuffer<float> devicePrevious(count), deviceCurrent(count), deviceNext(count);
    cudaCheck(cudaMemcpyAsync(deviceMask.data(), mask.data(), deviceMask.bytes(),
                              cudaMemcpyHostToDevice, stream_), "copy CUDA mask");
    cudaCheck(cudaMemcpyAsync(devicePrevious.data(), maskedPrevious.data(), devicePrevious.bytes(),
                              cudaMemcpyHostToDevice, stream_), "copy CUDA previous field");
    cudaCheck(cudaMemcpyAsync(deviceCurrent.data(), maskedCurrent.data(), deviceCurrent.bytes(),
                              cudaMemcpyHostToDevice, stream_), "copy CUDA current field");
    cudaCheck(cudaMemsetAsync(deviceNext.data(), 0, deviceNext.bytes(), stream_), "zero CUDA next field");
    // Keep these host staging buffers alive until every initialization copy finishes.
    synchronize();
    config_ = config;
    hostMask_ = std::move(mask);
    solid_ = std::move(deviceMask);
    previous_ = std::move(devicePrevious);
    current_ = std::move(deviceCurrent);
    next_ = std::move(deviceNext);
}

void CudaBackend::step(const std::vector<SourceIncrement>& sources)
{
    if (current_.size() == 0) {
        throw std::logic_error("CUDA backend must be initialized");
    }
    if (sources.size() > maxSourceTaps) {
        throw std::invalid_argument("Too many CUDA source increments");
    }
    SourceBatch batch{};
    for (const auto& source : sources) {
        if (source.cellIndex >= hostMask_.size() || hostMask_[source.cellIndex] || !std::isfinite(source.value)) {
            throw std::invalid_argument("Invalid CUDA source increment");
        }
        for (unsigned i = 0; i < batch.count; ++i) {
            if (source.cellIndex == batch.increments[i].cellIndex) {
                throw std::invalid_argument("Duplicate CUDA source increment");
            }
        }
        batch.increments[batch.count++] = source;
    }

    updateField<<<gridShape(config_, blockWidth_, blockHeight_), dim3(blockWidth_, blockHeight_), 0, stream_>>>(
        previous_.data(), current_.data(), next_.data(), solid_.data(), config_.width, config_.height,
        static_cast<float>(config_.rSquared()));
    cudaCheck(cudaGetLastError(), "launch CUDA stencil");
    if (batch.count) {
        // Kernel arguments are copied at launch; no asynchronously reused host array.
        injectSources<<<1, maxSourceTaps, 0, stream_>>>(next_.data(), batch);
        cudaCheck(cudaGetLastError(), "launch CUDA source injection");
    }
    // Queued kernels keep their original pointers. Swap ownership without copying fields.
    previous_.swap(current_);
    current_.swap(next_);
}

void CudaBackend::synchronize()
{
    cudaCheck(cudaStreamSynchronize(stream_), "synchronize CUDA wave stream");
}

void CudaBackend::beginDeviceTiming()
{
    if (!start_) {
        cudaCheck(cudaEventCreate(&start_), "create CUDA start event");
    }
    if (!stop_) {
        cudaCheck(cudaEventCreate(&stop_), "create CUDA stop event");
    }
    cudaCheck(cudaEventRecord(start_, stream_), "record CUDA start event");
}

void CudaBackend::endDeviceTiming()
{
    cudaCheck(cudaEventRecord(stop_, stream_), "record CUDA stop event");
}

std::optional<double> CudaBackend::deviceSeconds()
{
    float milliseconds = 0.0f;
    cudaCheck(cudaEventElapsedTime(&milliseconds, start_, stop_), "measure CUDA event interval");
    return static_cast<double>(milliseconds) / 1000.0;
}

void CudaBackend::copyCurrent(std::vector<float>& output)
{
    if (current_.size() == 0) {
        throw std::logic_error("CUDA backend must be initialized");
    }
    output.resize(current_.size());
    cudaCheck(cudaMemcpyAsync(output.data(), current_.data(), current_.bytes(), cudaMemcpyDeviceToHost, stream_),
              "copy CUDA snapshot");
    synchronize();
}

}
