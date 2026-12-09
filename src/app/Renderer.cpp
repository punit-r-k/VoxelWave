#include "app/Renderer.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace voxelwave {

Color probeColor(std::size_t index)
{
    static constexpr std::array<Color, 4> colors{
        Color{102, 213, 255, 255}, Color{252, 156, 102, 255},
        Color{141, 234, 169, 255}, Color{205, 174, 255, 255}};
    return colors[index % colors.size()];
}

Renderer::Renderer(int width, int height)
    : pixels_(gridSize(width, height), Color{22, 28, 38, 255})
{
    Image image{pixels_.data(), width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    texture_ = LoadTextureFromImage(image);
    if (texture_.id == 0) {
        throw std::runtime_error("Could not allocate the field texture");
    }
    // Blend adjacent texture samples when the viewport is scaled.
    SetTextureFilter(texture_, TEXTURE_FILTER_BILINEAR);
}

Renderer::~Renderer()
{
    UnloadTexture(texture_);
}

void Renderer::update(const std::vector<float>& field)
{
    if (field.size() != pixels_.size()) {
        throw std::invalid_argument("Field and texture sizes differ");
    }
    for (std::size_t i = 0; i < pixels_.size(); ++i) {
        const auto rgb = displayColor(field[i]);
        pixels_[i] = {rgb[0], rgb[1], rgb[2], 255};
    }
    UpdateTexture(texture_, pixels_.data());
}

void Renderer::draw(Viewport viewport, const Scene& scene, std::optional<BlockPosition> hover, int brush) const
{
    const Rectangle destination{viewport.x, viewport.y, viewport.width, viewport.height};
    DrawTexturePro(texture_, {0, 0, static_cast<float>(texture_.width), static_cast<float>(texture_.height)},
                   destination, {0, 0}, 0, WHITE);
    const float dx = viewport.width / scene.blocks.width();
    const float dy = viewport.height / scene.blocks.height();
    const auto blockRectangle = [&](int x, int y) {
        return Rectangle{viewport.x + x * dx, viewport.y + y * dy, dx, dy};
    };
    const Color grid{123, 144, 169, 36};
    if (dx >= 5 && dy >= 5) {
        for (int x = 1; x < scene.blocks.width(); ++x) {
            const float sx = viewport.x + x * dx;
            DrawLineV({sx, viewport.y}, {sx, viewport.y + viewport.height}, grid);
        }
        for (int y = 1; y < scene.blocks.height(); ++y) {
            const float sy = viewport.y + y * dy;
            DrawLineV({viewport.x, sy}, {viewport.x + viewport.width, sy}, grid);
        }
    }
    for (int y = 0; y < scene.blocks.height(); ++y) {
        for (int x = 0; x < scene.blocks.width(); ++x) {
            if (scene.blocks.at(x, y)) {
                const Rectangle block = blockRectangle(x, y);
                DrawRectangleRec(block, {76, 91, 112, 255});
                DrawRectangleLinesEx(block, 1, {110, 129, 153, 255});
            }
        }
    }
    for (const auto& source : scene.sources) {
        const auto box = blockRectangle(source.x, source.y);
        const Vector2 center{box.x + dx / 2, box.y + dy / 2};
        DrawCircleV(center, 8, {12, 19, 27, 255});
        DrawCircleV(center, 6, GOLD);
        if (source.directionDegrees) {
            constexpr double radiansPerDegree = 0.017453292519943295;
            const double angle = std::remainder(*source.directionDegrees, 360.0) * radiansPerDegree;
            const Vector2 axis{static_cast<float>(std::cos(angle)), static_cast<float>(std::sin(angle))};
            const Vector2 tip{center.x + 25 * axis.x, center.y + 25 * axis.y};
            const Vector2 base{tip.x - 8 * axis.x, tip.y - 8 * axis.y};
            DrawLineEx({center.x + 7 * axis.x, center.y + 7 * axis.y}, tip, 2.5f, GOLD);
            DrawLineEx(tip, {base.x - 5 * axis.y, base.y + 5 * axis.x}, 2.5f, GOLD);
            DrawLineEx(tip, {base.x + 5 * axis.y, base.y - 5 * axis.x}, 2.5f, GOLD);
        }
    }
    for (std::size_t index = 0; index < scene.probes.size(); ++index) {
        const auto& probe = scene.probes[index];
        const auto box = blockRectangle(probe.x, probe.y);
        const Vector2 center{box.x + dx / 2, box.y + dy / 2};
        DrawCircleV(center, 8, {12, 19, 27, 255});
        DrawCircleV(center, 6, probeColor(index));
        DrawCircleV(center, 3, {12, 19, 27, 255});
    }
    if (hover) {
        const int left = std::max(0, hover->x - (brush - 1) / 2);
        const int top = std::max(0, hover->y - (brush - 1) / 2);
        const int right = std::min(scene.blocks.width(), hover->x - (brush - 1) / 2 + brush);
        const int bottom = std::min(scene.blocks.height(), hover->y - (brush - 1) / 2 + brush);
        DrawRectangleLinesEx({viewport.x + left * dx, viewport.y + top * dy,
                              (right - left) * dx, (bottom - top) * dy}, 2, {252, 191, 109, 255});
    }
    DrawRectangleLinesEx(destination, 1, {104, 125, 151, 255});
}

}
