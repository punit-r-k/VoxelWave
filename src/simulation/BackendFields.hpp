#pragma once

#include "core/Grid.hpp"
#include "core/SimulationConfig.hpp"

#include <cmath>
#include <cstdint>
#include <vector>

namespace voxelwave {

template <typename Real>
void validateFieldShape(const SimulationConfig& config, const std::vector<std::uint8_t>& solid,
                        const std::vector<Real>& previous, const std::vector<Real>& current)
{
    config.validate();
    const auto count = config.cellCount();
    if (solid.size() != count || previous.size() != count || current.size() != count) {
        throw std::invalid_argument("Mask and initial fields must match the backend grid");
    }
}

template <typename Real>
void maskInitialFields(const SimulationConfig& config, std::vector<std::uint8_t>& mask,
                       const std::vector<Real>& previous, const std::vector<Real>& current,
                       Real* maskedPrevious, Real* maskedCurrent)
{
    for (int y = 0; y < config.height; ++y) {
        for (int x = 0; x < config.width; ++x) {
            const auto index = static_cast<std::size_t>(y) * config.width + x;
            if (mask[index] > 1 || !std::isfinite(previous[index]) || !std::isfinite(current[index])) {
                throw std::invalid_argument("Invalid mask or initial field value");
            }
            if (isBoundary(x, y, config.width, config.height)) {
                mask[index] = 1;
            }
            maskedPrevious[index] = mask[index] ? Real{} : previous[index];
            maskedCurrent[index] = mask[index] ? Real{} : current[index];
        }
    }
}

}
