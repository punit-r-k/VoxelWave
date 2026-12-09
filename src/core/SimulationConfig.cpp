#include "core/SimulationConfig.hpp"

#include "core/Grid.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace voxelwave {

void SimulationConfig::validate() const
{
    if (width < 3 || height < 3) {
        throw std::invalid_argument("Simulation needs at least 3 samples on each axis");
    }
    if (!std::isfinite(waveSpeed) || waveSpeed <= 0 ||
        !std::isfinite(cellSize) || cellSize <= 0 ||
        !std::isfinite(courant) || courant <= 0 || courant > std::sqrt(0.5)) {
        throw std::invalid_argument("Invalid wave speed, cell size or Courant number");
    }
    if (!std::isfinite(dt()) || dt() <= 0 || rSquared() <= 0) {
        throw std::invalid_argument("Derived simulation coefficients are out of range");
    }
    if (cellCount() > std::vector<double>().max_size()) {
        throw std::length_error("Simulation grid exceeds field storage limits");
    }
}

std::size_t SimulationConfig::cellCount() const
{
    return gridSize(width, height);
}

double SimulationConfig::dt() const noexcept
{
    return courant * cellSize / waveSpeed;
}

double SimulationConfig::rSquared() const noexcept
{
    return courant * courant;
}

int sampleExtent(int blocks, int cellsPerBlock)
{
    if (blocks <= 0 || cellsPerBlock <= 0) {
        throw std::invalid_argument("Block count and subdivision must be positive");
    }
    if (blocks > std::numeric_limits<int>::max() / cellsPerBlock) {
        throw std::length_error("Block subdivision exceeds the sample coordinate range");
    }
    return blocks * cellsPerBlock;
}

}
