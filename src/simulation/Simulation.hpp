#pragma once

#include "core/Scene.hpp"
#include "simulation/IBackend.hpp"

#include <memory>

namespace voxelwave {

class Simulation {
public:
    Simulation(CompiledScene scene, std::unique_ptr<IBackend> backend);

    void reset();
    void advance(std::uint64_t steps);
    void snapshot(std::vector<float>& output);

    const CompiledScene& scene() const noexcept { return scene_; }
    int threadCount() const noexcept { return backend_->threadCount(); }
    const char* backendName() const noexcept { return backend_->name(); }
    std::uint64_t stepIndex() const noexcept { return stepIndex_; }
    double time() const noexcept { return static_cast<double>(stepIndex_) * scene_.config.dt(); }

private:
    CompiledScene scene_;
    std::unique_ptr<IBackend> backend_;
    std::uint64_t stepIndex_ = 0;
    std::vector<SourceTap> sourceTaps_;
    std::vector<SourceIncrement> increments_;
};

}
