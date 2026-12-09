#include "app/WorldEditor.hpp"

#include <algorithm>
#include <cmath>

namespace voxelwave {

EditorLayout editorLayout(int windowWidth, int windowHeight, int blocksWide, int blocksHigh)
{
    constexpr float margin = 16;
    constexpr float header = 68;
    constexpr float footer = 46;
    constexpr float inset = 12;
    constexpr float legendHeight = 40;
    const float sidebarWidth = std::clamp(windowWidth * 0.295f, 306.0f, 470.0f);
    const float contentHeight = std::max(0.0f, windowHeight - header - footer);
    const float canvasWidth = std::max(0.0f, windowWidth - 3 * margin - sidebarWidth);
    const Viewport canvas{margin, header, canvasWidth, contentHeight};
    const Viewport sidebar{canvas.x + canvas.width + margin, header, sidebarWidth, contentHeight};
    const float availableWidth = std::max(0.0f, canvas.width - 2 * inset);
    const float availableHeight = std::max(0.0f, canvas.height - 2 * inset - legendHeight);
    const float pixelsPerBlock = std::min(availableWidth / blocksWide, availableHeight / blocksHigh);
    const float width = pixelsPerBlock * blocksWide;
    const float height = pixelsPerBlock * blocksHigh;
    const Viewport field{canvas.x + inset + (availableWidth - width) / 2,
                         canvas.y + inset + (availableHeight - height) / 2, width, height};
    return {canvas, field, sidebar, header + contentHeight,
            std::clamp(contentHeight / 740.0f, 0.66f, 1.17f)};
}

std::optional<BlockPosition> blockAt(Viewport bounds, float x, float y, int width, int height)
{
    if (!(x >= bounds.x && y >= bounds.y &&
          x < bounds.x + bounds.width && y < bounds.y + bounds.height)) {
        return std::nullopt;
    }
    return BlockPosition{
        std::min(width - 1, static_cast<int>((x - bounds.x) * width / bounds.width)),
        std::min(height - 1, static_cast<int>((y - bounds.y) * height / bounds.height))};
}

Viewport fieldBlockBounds(Viewport field, const Scene& scene, BlockPosition block)
{
    const float width = field.width / scene.blocks.width();
    const float height = field.height / scene.blocks.height();
    return {field.x + block.x * width, field.y + block.y * height, width, height};
}

std::optional<FieldHover> fieldObjectAt(Viewport field, const Scene& scene, float x, float y)
{
    const auto block = blockAt(field, x, y, scene.blocks.width(), scene.blocks.height());
    if (!block) {
        return std::nullopt;
    }

    // A marker can extend across a block edge on small viewports. Pick the closest visible marker.
    constexpr float markerRadius = 10.0f;
    float nearest = markerRadius * markerRadius;
    std::optional<FieldHover> hit;
    const auto acceptMarker = [&](int blockX, int blockY) {
        const auto bounds = fieldBlockBounds(field, scene, {blockX, blockY});
        const float dx = x - (bounds.x + bounds.width / 2);
        const float dy = y - (bounds.y + bounds.height / 2);
        const float squaredDistance = dx * dx + dy * dy;
        if (squaredDistance > nearest) {
            return false;
        }
        if (hit && squaredDistance == nearest) {
            return hit->block.x == blockX && hit->block.y == blockY;
        }
        nearest = squaredDistance;
        hit = FieldHover{{blockX, blockY}, std::nullopt, std::nullopt};
        return true;
    };
    for (std::size_t index = 0; index < scene.sources.size(); ++index) {
        const auto& source = scene.sources[index];
        if (acceptMarker(source.x, source.y)) {
            hit->source = index;
        }
    }
    for (std::size_t index = 0; index < scene.probes.size(); ++index) {
        const auto& probe = scene.probes[index];
        if (acceptMarker(probe.x, probe.y) && !hit->probe) {
            hit->probe = index;
        }
    }
    if (!hit && scene.blocks.at(block->x, block->y)) {
        hit = FieldHover{*block, std::nullopt, std::nullopt};
    }
    return hit;
}

bool placeInitialPulse(Scene& scene, BlockPosition sample)
{
    const auto& config = scene.config;
    if (sample.x <= 0 || sample.x >= config.width - 1 || sample.y <= 0 || sample.y >= config.height - 1 ||
        scene.blocks.at(sample.x / scene.cellsPerBlock, sample.y / scene.cellsPerBlock)) {
        return false;
    }
    auto& initial = scene.initial;
    if (initial.type == InitialType::Gaussian && initial.centerX == sample.x && initial.centerY == sample.y) {
        return false;
    }
    initial.type = InitialType::Gaussian;
    initial.centerX = sample.x;
    initial.centerY = sample.y;
    return true;
}

bool paintBlocks(Scene& scene, BlockPosition center, int brush, bool wall)
{
    const int size = std::clamp(brush, 1, 4);
    const int left = center.x - (size - 1) / 2;
    const int top = center.y - (size - 1) / 2;
    bool changed = false;
    for (int y = std::max(0, top); y < std::min(top + size, scene.blocks.height()); ++y) {
        for (int x = std::max(0, left); x < std::min(left + size, scene.blocks.width()); ++x) {
            const auto atBlock = [x, y](const auto& marker) { return marker.x == x && marker.y == y; };
            if (wall && (std::any_of(scene.sources.begin(), scene.sources.end(), atBlock) ||
                         std::any_of(scene.probes.begin(), scene.probes.end(), atBlock))) {
                continue;
            }
            auto& block = scene.blocks.at(x, y);
            if (block != wall) {
                block = wall;
                changed = true;
            }
        }
    }
    return changed;
}

std::array<std::uint8_t, 3> displayColor(float field)
{
    if (!std::isfinite(field)) {
        return {255, 0, 255};
    }
    constexpr std::array<int, 3> neutral{22, 28, 38};
    constexpr std::array<int, 3> positive{255, 183, 81};
    constexpr std::array<int, 3> negative{48, 144, 255};
    const auto& endpoint = field < 0.0f ? negative : positive;
    const float fraction = std::min(std::abs(field), 1.0f);
    std::array<std::uint8_t, 3> result{};
    for (std::size_t channel = 0; channel < result.size(); ++channel) {
        const float component = neutral[channel] + fraction * (endpoint[channel] - neutral[channel]);
        result[channel] = static_cast<std::uint8_t>(component + 0.5f);
    }
    return result;
}

double previewStepsPerFrame(const Scene& scene, int batchLimit)
{
    double frequency = 0.0;
    for (const auto& source : scene.sources) {
        if (source.enabled && source.type == SourceType::Sine && source.amplitude != 0.0) {
            frequency = std::max(frequency, source.frequencyHz);
        }
    }
    if (frequency == 0.0) {
        return batchLimit;
    }

    // Slow on-screen playback while keeping each simulation step and source sample exact.
    constexpr double displayedCyclesPerSecond = 2.0;
    const double cyclesPerStep = frequency * scene.config.dt();
    return std::min<double>(batchLimit, (displayedCyclesPerSecond / editorTargetFps) / cyclesPerStep);
}

int takePreviewSteps(double stepsPerFrame, double& remainder)
{
    // Carry sub-step time forward so even a fast source can advance without skipping cycles.
    const double budget = stepsPerFrame + remainder;
    const int steps = static_cast<int>(budget);
    remainder = budget - steps;
    return steps;
}

double expandProbeRange(double range, float sample)
{
    const double magnitude = std::abs(static_cast<double>(sample));
    if (std::isfinite(magnitude)) {
        while (range < magnitude) {
            range *= 2.0;
        }
    }
    // Keep the scale when a large peak scrolls out of the visible history.
    return range;
}

}
