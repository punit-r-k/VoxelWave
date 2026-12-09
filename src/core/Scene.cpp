#include "core/Scene.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace voxelwave {
namespace {

SimulationConfig sceneConfig(int width, int height, int subdivision)
{
    SimulationConfig config{sampleExtent(width, subdivision), sampleExtent(height, subdivision)};
    config.validate();
    return config;
}

template <typename Marker>
void mapMarker(Marker& marker, const Scene& scene, const CompiledScene& compiled)
{
    if (scene.blocks.at(marker.x, marker.y) != 0) {
        throw std::invalid_argument("Source or probe occupies a wall block");
    }
    // Each logical block expands to k by k samples. Use its center sample.
    marker.x = marker.x * scene.cellsPerBlock + scene.cellsPerBlock / 2;
    marker.y = marker.y * scene.cellsPerBlock + scene.cellsPerBlock / 2;
    if (isBoundary(marker.x, marker.y, compiled.config.width, compiled.config.height)) {
        throw std::invalid_argument("Source or probe occupies the fixed boundary");
    }
}

}

Scene::Scene(int widthBlocks, int heightBlocks, int subdivision)
    : cellsPerBlock(subdivision), config(sceneConfig(widthBlocks, heightBlocks, subdivision)),
      blocks(widthBlocks, heightBlocks)
{
}

void validateInitial(const InitialCondition& initial, const SimulationConfig& config)
{
    if (initial.type == InitialType::Gaussian) {
        if (!std::isfinite(initial.centerX) || initial.centerX < 0 || initial.centerX > config.width - 1 ||
            !std::isfinite(initial.centerY) || initial.centerY < 0 || initial.centerY > config.height - 1 ||
            !std::isfinite(initial.sigmaCells) || initial.sigmaCells <= 0 ||
            !std::isfinite(initial.amplitude) || std::abs(initial.amplitude) > std::numeric_limits<float>::max()) {
            throw std::invalid_argument("Invalid Gaussian displacement");
        }
    } else if (initial.type != InitialType::Zero) {
        throw std::invalid_argument("Unknown initial field type");
    }
}

bool underResolved(const WaveSource& source, const SimulationConfig& config)
{
    return source.enabled && source.type == SourceType::Sine &&
           (config.waveSpeed / source.frequencyHz) / config.cellSize < 10.0;
}

void validateSource(const WaveSource& source, const SimulationConfig& config)
{
    if (!std::isfinite(source.amplitude) ||
        std::abs(source.amplitude) > std::numeric_limits<float>::max()) {
        throw std::invalid_argument("Source amplitude is outside the supported range");
    }
    if (!std::isfinite(source.phaseRad) || !std::isfinite(source.centerTime) ||
        !std::isfinite(source.sigmaTime) || source.sigmaTime <= 0 ||
        !std::isfinite(source.frequencyHz)) {
        throw std::invalid_argument("Invalid source parameters");
    }
    if (source.type == SourceType::Sine &&
        (source.frequencyHz <= 0 || source.frequencyHz >= 0.5 / config.dt())) {
        throw std::invalid_argument("Sine source frequency must be below Nyquist and positive");
    }
    if (source.directionDegrees && (!std::isfinite(*source.directionDegrees) || source.type != SourceType::Sine)) {
        throw std::invalid_argument("Direction requires a sine source and a finite heading");
    }
    if (source.type != SourceType::GaussianTime && source.type != SourceType::Sine) {
        throw std::invalid_argument("Unknown source type");
    }
}

std::vector<SourceTap> compileSourceTaps(const CompiledScene& scene)
{
    const auto& config = scene.config;
    std::vector<SourceTap> taps;
    taps.reserve(scene.sources.size() * 2);
    const auto freeCell = [&](int x, int y) {
        if (x <= 0 || x >= config.width - 1 || y <= 0 || y >= config.height - 1) {
            throw std::invalid_argument("Source emitters must be inside the fixed boundary");
        }
        const auto index = static_cast<std::size_t>(y) * config.width + x;
        if (scene.solid[index]) {
            throw std::invalid_argument("Source emitters need a clear path through free cells");
        }
        return index;
    };
    const auto addTap = [&](SourceTap tap) {
        if (std::any_of(taps.begin(), taps.end(), [&](const auto& other) { return tap.cellIndex == other.cellIndex; })) {
            throw std::invalid_argument("Two source emitters occupy the same sample");
        }
        taps.push_back(tap);
    };
    for (std::size_t i = 0; i < scene.sources.size(); ++i) {
        const auto& source = scene.sources[i];
        validateSource(source, config);
        const auto anchor = freeCell(source.x, source.y);
        if (!source.directionDegrees) {
            addTap({i, anchor, 0.0, 1.0});
            continue;
        }

        // A quarter wavelength keeps the delayed pair in phase forward and near cancellation behind it.
        constexpr double radiansPerDegree = 0.017453292519943295;
        const double angle = std::remainder(*source.directionDegrees, 360.0) * radiansPerDegree;
        const double quarter = 0.25 * config.courant / (source.frequencyHz * config.dt());
        const double endX = source.x + std::round(quarter * std::cos(angle));
        const double endY = source.y + std::round(quarter * std::sin(angle));
        if (!(endX > 0 && endX < config.width - 1 && endY > 0 && endY < config.height - 1)) {
            throw std::invalid_argument("Directed source needs room for its forward emitter");
        }
        const int offsetX = static_cast<int>(endX) - source.x;
        const int offsetY = static_cast<int>(endY) - source.y;
        const int pathSteps = std::max(std::abs(offsetX), std::abs(offsetY));
        if (pathSteps == 0) {
            throw std::invalid_argument("Directed source wavelength is too short for the grid");
        }
        std::size_t front = anchor;
        for (int step = 1; step <= pathSteps; ++step) {
            const double fraction = static_cast<double>(step) / pathSteps;
            front = freeCell(source.x + static_cast<int>(std::round(offsetX * fraction)),
                             source.y + static_cast<int>(std::round(offsetY * fraction)));
        }
        const double delay = std::hypot(offsetX, offsetY) * (config.dt() / config.courant);
        if (!std::isfinite(delay) || delay <= 0) {
            throw std::invalid_argument("Directed source delay is outside the simulated time range");
        }
        addTap({i, anchor, 0.0, 0.5});
        addTap({i, front, delay, 0.5});
    }
    return taps;
}

CompiledScene compileScene(const Scene& scene)
{
    scene.config.validate();
    validateInitial(scene.initial, scene.config);
    if (scene.config.width != sampleExtent(scene.blocks.width(), scene.cellsPerBlock) ||
        scene.config.height != sampleExtent(scene.blocks.height(), scene.cellsPerBlock)) {
        throw std::invalid_argument("Sample dimensions do not match the block subdivision");
    }
    if (scene.sources.size() > maxSceneMarkers || scene.probes.size() > maxSceneMarkers) {
        throw std::invalid_argument("A scene can have at most 16 sources and 16 probes");
    }
    CompiledScene result{scene.config, {}, scene.initial, scene.sources, scene.probes};
    for (auto& source : result.sources) {
        mapMarker(source, scene, result);
    }
    for (auto& probe : result.probes) {
        mapMarker(probe, scene, result);
    }

    const int width = result.config.width;
    const int height = result.config.height;
    result.solid.resize(result.config.cellCount());
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const auto block = scene.blocks.at(x / scene.cellsPerBlock, y / scene.cellsPerBlock);
            if (block > 1) {
                throw std::invalid_argument("Unknown logical block material");
            }
            result.solid[static_cast<std::size_t>(y) * width + x] =
                isBoundary(x, y, width, height) || block != 0;
        }
    }
    compileSourceTaps(result);
    return result;
}

}
