#pragma once

#include "core/Scene.hpp"

#include <array>
#include <optional>

namespace voxelwave {

inline constexpr int editorTargetFps = 60;
inline constexpr double initialProbeRange = 0.002;

struct Viewport {
    float x;
    float y;
    float width;
    float height;
};

struct EditorLayout {
    Viewport canvas;
    Viewport field;
    Viewport sidebar;
    float footerY;
    float scale;
};

struct BlockPosition {
    int x;
    int y;
};

struct FieldHover {
    BlockPosition block;
    std::optional<std::size_t> source;
    std::optional<std::size_t> probe;
};

EditorLayout editorLayout(int windowWidth, int windowHeight, int blocksWide, int blocksHigh);
std::optional<BlockPosition> blockAt(Viewport bounds, float x, float y, int width, int height);
Viewport fieldBlockBounds(Viewport field, const Scene& scene, BlockPosition block);
std::optional<FieldHover> fieldObjectAt(Viewport field, const Scene& scene, float x, float y);
bool placeInitialPulse(Scene& scene, BlockPosition sample);
bool paintBlocks(Scene& scene, BlockPosition center, int brush, bool wall);
std::array<std::uint8_t, 3> displayColor(float field);
double previewStepsPerFrame(const Scene& scene, int batchLimit);
int takePreviewSteps(double stepsPerFrame, double& remainder);
double expandProbeRange(double range, float sample);

}
