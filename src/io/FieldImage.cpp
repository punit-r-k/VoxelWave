#include "io/FieldImage.hpp"

#include "core/Grid.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>

namespace voxelwave {

std::array<std::uint8_t, 3> fieldColor(float field, float scale)
{
    if (!std::isfinite(field)) {
        return {255, 0, 255};
    }
    const float value = std::clamp(field / scale, -1.0f, 1.0f);
    const auto dim = static_cast<std::uint8_t>(245.0f * (1.0f - std::abs(value)));
    return value < 0 ? std::array<std::uint8_t, 3>{dim, dim, 245}
                     : std::array<std::uint8_t, 3>{245, dim, dim};
}

void writePpm(const std::string& path, int width, int height, const std::vector<float>& field)
{
    if (gridSize(width, height) != field.size()) {
        throw std::invalid_argument("PPM field shape mismatch");
    }
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Could not open snapshot: " + path);
    }
    output << "P6\n" << width << ' ' << height << "\n255\n";
    for (float value : field) {
        const auto rgb = fieldColor(value, 0.25f);
        output.write(reinterpret_cast<const char*>(rgb.data()), rgb.size());
    }
    output.close();
    if (!output) {
        throw std::runtime_error("Could not write snapshot: " + path);
    }
}

}
