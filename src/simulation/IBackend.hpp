#pragma once

#include "core/SimulationConfig.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace voxelwave {

struct SourceIncrement {
    std::size_t cellIndex;
    float value;
};

class IBackend {
public:
    virtual ~IBackend() = default;
    virtual void initialize(const SimulationConfig& config,
                            const std::vector<std::uint8_t>& solid,
                            const std::vector<float>& previous,
                            const std::vector<float>& current) = 0;
    // Evaluate the stencil, add distinct source increments and rotate storage.
    virtual void step(const std::vector<SourceIncrement>& sources) = 0;
    virtual void synchronize() = 0;
    virtual void copyCurrent(std::vector<float>& output) = 0;
    virtual void beginDeviceTiming() {}
    virtual void endDeviceTiming() {}
    virtual std::optional<double> deviceSeconds() { return std::nullopt; }
    virtual int threadCount() const noexcept { return 1; }
    virtual const char* name() const noexcept = 0;
};

}
