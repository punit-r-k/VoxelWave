#pragma once

#include "core/Grid.hpp"
#include "core/SimulationConfig.hpp"
#include "core/WaveSource.hpp"

#include <cstdint>
#include <vector>

namespace voxelwave {

enum class InitialType { Zero, Gaussian };

struct InitialCondition {
    InitialType type = InitialType::Zero;
    double centerX = 0.0;
    double centerY = 0.0;
    double amplitude = 1.0;
    double sigmaCells = 8.0;
};

inline constexpr std::size_t maxSceneMarkers = 16;
inline constexpr std::size_t maxSourceTaps = 2 * maxSceneMarkers;

struct SourceTap {
    std::size_t sourceIndex;
    std::size_t cellIndex;
    double delay;
    double weight;
};

struct Scene {
    explicit Scene(int widthBlocks = 64, int heightBlocks = 64, int subdivision = 8);

    int cellsPerBlock;
    SimulationConfig config;
    Grid<std::uint8_t> blocks;
    InitialCondition initial;
    // Positions in an editable scene use block coordinates.
    std::vector<WaveSource> sources;
    std::vector<Probe> probes;
};

struct CompiledScene {
    SimulationConfig config;
    std::vector<std::uint8_t> solid;
    InitialCondition initial;
    // Compiled positions use sample coordinates.
    std::vector<WaveSource> sources;
    std::vector<Probe> probes;
};

CompiledScene compileScene(const Scene& scene);
std::vector<SourceTap> compileSourceTaps(const CompiledScene& scene);
void validateInitial(const InitialCondition& initial, const SimulationConfig& config);
bool underResolved(const WaveSource& source, const SimulationConfig& config);
void validateSource(const WaveSource& source, const SimulationConfig& config);

}
