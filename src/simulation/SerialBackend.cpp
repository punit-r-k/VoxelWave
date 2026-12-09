#include "simulation/SerialBackend.hpp"

namespace voxelwave {

void SerialBackend::initialize(const SimulationConfig& config, const std::vector<std::uint8_t>& solid,
                               const std::vector<float>& previous, const std::vector<float>& current)
{
    fields_.initialize(config, solid, previous, current);
}

void SerialBackend::step(const std::vector<SourceIncrement>& sources)
{
    fields_.step(sources, [this](const float* previous, const float* current, float* next,
                                const std::uint8_t* solid, int height, std::size_t width, float rSquared) {
        updateInterior(previous, current, next, solid, height, width, rSquared);
    });
}

void SerialBackend::updateInterior(const float* previous, const float* current, float* next,
                                   const std::uint8_t* solid, int height, std::size_t width, float rSquared)
{
    updateSerial(previous, current, next, solid, height, width, rSquared, traversal_);
}

void SerialBackend::copyCurrent(std::vector<float>& output)
{
    fields_.copyCurrent(output);
}

}
