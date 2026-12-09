#include "simulation/Simulation.hpp"

#include "core/InitialFields.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace voxelwave {
namespace {

std::size_t freeIndex(int x, int y, const CompiledScene& scene)
{
    const auto& config = scene.config;
    if (x <= 0 || x >= config.width - 1 || y <= 0 || y >= config.height - 1) {
        throw std::invalid_argument("Source or probe must be inside the fixed boundary");
    }
    const auto index = static_cast<std::size_t>(y) * config.width + x;
    if (scene.solid[index]) {
        throw std::invalid_argument("Source or probe occupies a wall");
    }
    return index;
}

}

Simulation::Simulation(CompiledScene scene, std::unique_ptr<IBackend> backend)
    : scene_(std::move(scene)), backend_(std::move(backend))
{
    const auto& config = scene_.config;
    config.validate();
    if (!backend_ || scene_.solid.size() != config.cellCount()) {
        throw std::invalid_argument("Simulation requires a backend and a matching mask");
    }
    if (scene_.sources.size() > maxSceneMarkers || scene_.probes.size() > maxSceneMarkers) {
        throw std::invalid_argument("Too many scene markers");
    }
    const auto& initial = scene_.initial;
    validateInitial(initial, config);
    sourceTaps_ = compileSourceTaps(scene_);
    increments_.reserve(sourceTaps_.size());
    for (const auto& probe : scene_.probes) {
        freeIndex(probe.x, probe.y, scene_);
    }
    reset();
}

void Simulation::reset()
{
    const auto fields = makeInitialFields<float>(scene_);
    backend_->initialize(scene_.config, scene_.solid, fields.previous, fields.current);
    stepIndex_ = 0;
}

void Simulation::advance(std::uint64_t steps)
{
    const auto dt = scene_.config.dt();
    if (steps > std::numeric_limits<std::uint64_t>::max() - stepIndex_ ||
        !std::isfinite(static_cast<double>(stepIndex_ + steps) * dt)) {
        throw std::overflow_error("Simulation time range exceeded");
    }
    while (steps > 0) {
        const double nextTime = static_cast<double>(stepIndex_ + 1) * dt;
        increments_.clear();
        for (const auto& tap : sourceTaps_) {
            const auto& source = scene_.sources[tap.sourceIndex];
            if (source.enabled && nextTime >= tap.delay) {
                const auto value = evaluateSource(source, nextTime - tap.delay) * tap.weight;
                increments_.push_back({tap.cellIndex, static_cast<float>(value)});
            }
        }
        backend_->step(increments_);
        ++stepIndex_;
        --steps;
    }
    backend_->synchronize();
}

void Simulation::snapshot(std::vector<float>& output)
{
    backend_->copyCurrent(output);
}

}
