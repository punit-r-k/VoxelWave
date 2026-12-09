#pragma once

#include "core/Grid.hpp"

#include <cuda_runtime_api.h>

#include <stdexcept>
#include <string>
#include <utility>

namespace voxelwave {

inline void cudaCheck(cudaError_t result, const char* operation)
{
    if (result != cudaSuccess) {
        throw std::runtime_error(std::string(operation) + ": " + cudaGetErrorString(result));
    }
}

template <typename T>
class DeviceBuffer {
public:
    DeviceBuffer() = default;

    explicit DeviceBuffer(std::size_t count) : count_(count)
    {
        if (count_ != 0) {
            void* memory = nullptr;
            cudaCheck(cudaMalloc(&memory, checkedProduct(count_, sizeof(T))), "cudaMalloc");
            pointer_ = static_cast<T*>(memory);
        }
    }

    ~DeviceBuffer()
    {
        if (pointer_) {
            (void)cudaFree(pointer_);
        }
    }

    DeviceBuffer(const DeviceBuffer&) = delete;
    DeviceBuffer& operator=(const DeviceBuffer&) = delete;

    DeviceBuffer(DeviceBuffer&& other) noexcept
        : pointer_(std::exchange(other.pointer_, nullptr)), count_(std::exchange(other.count_, 0))
    {
    }

    DeviceBuffer& operator=(DeviceBuffer&& other) noexcept
    {
        DeviceBuffer moved(std::move(other));
        swap(moved);
        return *this;
    }

    void swap(DeviceBuffer& other) noexcept
    {
        std::swap(pointer_, other.pointer_);
        std::swap(count_, other.count_);
    }

    T* data() noexcept { return pointer_; }
    const T* data() const noexcept { return pointer_; }
    std::size_t size() const noexcept { return count_; }
    std::size_t bytes() const noexcept { return count_ * sizeof(T); }

private:
    T* pointer_ = nullptr;
    std::size_t count_ = 0;
};

}
