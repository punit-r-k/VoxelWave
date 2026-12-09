#pragma once

#include <cstddef>

namespace voxelwave {

struct SimulationConfig {
    int width = 512;
    int height = 512;
    double waveSpeed = 343.0;
    double cellSize = 0.02;
    double courant = 0.5;

    void validate() const;
    std::size_t cellCount() const;
    double dt() const noexcept;
    double rSquared() const noexcept;
};

int sampleExtent(int blocks, int cellsPerBlock);

}
