#pragma once

#include "simulation/DeviceBuffer.hpp"
#include "simulation/IBackend.hpp"

namespace voxelwave {

bool cudaDeviceAvailable(std::string& reason);

class CudaBackend final : public IBackend {
public:
    explicit CudaBackend(int blockX = 16, int blockY = 16);
    ~CudaBackend() override;
    CudaBackend(const CudaBackend&) = delete;
    CudaBackend& operator=(const CudaBackend&) = delete;

    void initialize(const SimulationConfig& config, const std::vector<std::uint8_t>& solid,
                    const std::vector<float>& previous, const std::vector<float>& current) override;
    void step(const std::vector<SourceIncrement>& sources) override;
    void synchronize() override;
    void copyCurrent(std::vector<float>& output) override;
    void beginDeviceTiming() override;
    void endDeviceTiming() override;
    std::optional<double> deviceSeconds() override;
    const char* name() const noexcept override { return "cuda"; }

private:
    unsigned blockWidth_;
    unsigned blockHeight_;
    cudaEvent_t start_ = nullptr;
    cudaEvent_t stop_ = nullptr;
    cudaStream_t stream_ = nullptr;
    cudaDeviceProp device_{};
    SimulationConfig config_;
    std::vector<std::uint8_t> hostMask_;
    DeviceBuffer<std::uint8_t> solid_;
    DeviceBuffer<float> previous_;
    DeviceBuffer<float> current_;
    DeviceBuffer<float> next_;
};

}
