#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace voxelwave {

std::array<std::uint8_t, 3> fieldColor(float field, float scale);
void writePpm(const std::string& path, int width, int height, const std::vector<float>& field);

}
