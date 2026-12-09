#pragma once

#include "core/Scene.hpp"

#include <array>
#include <string>
#include <string_view>

namespace voxelwave {

inline constexpr std::array<std::string_view, 7> builtInScenes{
    "open_space", "reflecting_wall", "single_slit", "double_slit", "minecraft_house", "underground_tunnel",
    "directed_source"};

Scene builtInScene(std::string_view name);
bool jsonAvailable() noexcept;
Scene loadScene(const std::string& path);
void saveScene(const Scene& scene, const std::string& path);

}
