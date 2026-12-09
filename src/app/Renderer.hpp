#pragma once

#include "app/WorldEditor.hpp"

#include <raylib.h>
#include <vector>

namespace voxelwave {

Color probeColor(std::size_t index);

class Renderer {
public:
    Renderer(int width, int height);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void update(const std::vector<float>& field);
    void draw(Viewport viewport, const Scene& scene, std::optional<BlockPosition> hover, int brush) const;

private:
    std::vector<Color> pixels_;
    Texture2D texture_{};
};

}
