#pragma once

#include "core/Scene.hpp"
#include "core/Stencil.hpp"

#include <cmath>

namespace voxelwave {

template <typename Real>
struct InitialFields {
    std::vector<Real> previous;
    std::vector<Real> current;
};

template <typename Real>
InitialFields<Real> makeInitialFields(const CompiledScene& scene)
{
    const auto& config = scene.config;
    const auto count = config.cellCount();
    InitialFields<Real> field{std::vector<Real>(count), std::vector<Real>(count)};
    if (scene.initial.type == InitialType::Zero) {
        return field;
    }
    const auto& initial = scene.initial;
    for (int y = 1; y < config.height - 1; ++y) {
        for (int x = 1; x < config.width - 1; ++x) {
            const auto index = static_cast<std::size_t>(y) * config.width + x;
            if (!scene.solid[index]) {
                const double dx = (x - initial.centerX) / initial.sigmaCells;
                const double dy = (y - initial.centerY) / initial.sigmaCells;
                field.current[index] = static_cast<Real>(initial.amplitude * std::exp(-0.5 * (dx * dx + dy * dy)));
            }
        }
    }
    // Half the stencil acceleration gives zero initial velocity in the centered scheme.
    const auto halfRSquared = static_cast<Real>(0.5 * config.rSquared());
    for (int y = 1; y < config.height - 1; ++y) {
        for (int x = 1; x < config.width - 1; ++x) {
            const auto index = static_cast<std::size_t>(y) * config.width + x;
            if (!scene.solid[index]) {
                field.previous[index] = field.current[index]
                    + halfRSquared * laplacian(field.current.data(), index, config.width);
            }
        }
    }
    return field;
}

}
