#pragma once

#include "simulation/SerialBackend.hpp"

namespace voxelwave {

class OpenMPBackend final : public SerialBackend {
public:
    explicit OpenMPBackend(int threads = 0);
    const char* name() const noexcept override { return "omp"; }
    int threadCount() const noexcept override { return actualThreads_; }

protected:
    void updateInterior(const float* previous, const float* current, float* next,
                        const std::uint8_t* solid, int height, std::size_t width, float rSquared) override;

private:
    int requestedThreads_;
    int actualThreads_ = 1;
};

}
