#pragma once

#include "core/FieldState.hpp"
#include "core/Stencil.hpp"
#include "simulation/BackendFields.hpp"
#include "simulation/IBackend.hpp"

#include <algorithm>
#include <utility>

namespace voxelwave {

template <typename Real>
class CpuFields {
public:
    void initialize(const SimulationConfig& config, const std::vector<std::uint8_t>& solid,
                    const std::vector<Real>& previous, const std::vector<Real>& current)
    {
        validateFieldShape(config, solid, previous, current);
        auto mask = solid;
        FieldState<Real> fields(config.cellCount());
        maskInitialFields(config, mask, previous, current, fields.previousData(), fields.currentData());
        config_ = config;
        solid_ = std::move(mask);
        fields_ = std::move(fields);
    }

    template <typename UpdateInterior>
    void step(const std::vector<SourceIncrement>& sources, UpdateInterior update)
    {
        if (solid_.empty()) {
            throw std::logic_error("CPU backend must be initialized");
        }
        for (const auto& source : sources) {
            if (source.cellIndex >= solid_.size() || solid_[source.cellIndex] || !std::isfinite(source.value)) {
                throw std::invalid_argument("Invalid backend source increment");
            }
        }
        const auto width = static_cast<std::size_t>(config_.width);
        const auto rSquared = static_cast<Real>(config_.rSquared());
        auto* next = fields_.nextData();
        std::fill_n(next, width, Real{});
        std::fill_n(next + static_cast<std::size_t>(config_.height - 1) * width, width, Real{});
        update(fields_.previous().data(), fields_.current().data(), next, solid_.data(),
               config_.height, width, rSquared);
        for (const auto& source : sources) {
            next[source.cellIndex] += static_cast<Real>(source.value);
        }
        fields_.rotate();
    }

    void stepSerial(const std::vector<SourceIncrement>& sources, Traversal traversal = Traversal::Row)
    {
        step(sources, [traversal](const Real* previous, const Real* current, Real* next,
                                  const std::uint8_t* solid, int height, std::size_t width, Real rSquared) {
            updateSerial(previous, current, next, solid, height, width, rSquared, traversal);
        });
    }

    void copyCurrent(std::vector<Real>& output) const
    {
        if (solid_.empty()) {
            throw std::logic_error("CPU backend must be initialized");
        }
        output = fields_.current();
    }

private:
    SimulationConfig config_;
    std::vector<std::uint8_t> solid_;
    FieldState<Real> fields_{0};
};

}
