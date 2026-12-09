#pragma once

#include "simulation/CpuFields.hpp"

namespace voxelwave {

class SerialBackend : public IBackend {
public:
    explicit SerialBackend(Traversal traversal = Traversal::Row) : traversal_(traversal) {}

    void initialize(const SimulationConfig& config, const std::vector<std::uint8_t>& solid,
                    const std::vector<float>& previous, const std::vector<float>& current) override;
    void step(const std::vector<SourceIncrement>& sources) override;
    void synchronize() override {}
    void copyCurrent(std::vector<float>& output) override;
    const char* name() const noexcept override { return "serial"; }

protected:
    virtual void updateInterior(const float* previous, const float* current, float* next,
                                const std::uint8_t* solid, int height, std::size_t width, float rSquared);

private:
    Traversal traversal_;
    CpuFields<float> fields_;
};

}
