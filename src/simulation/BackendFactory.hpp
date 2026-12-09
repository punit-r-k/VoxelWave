#pragma once

#include "simulation/IBackend.hpp"

#include <memory>
#include <string_view>

namespace voxelwave {

std::unique_ptr<IBackend> makeBackend(std::string_view name, int threads = 0, int blockX = 16, int blockY = 16);
std::vector<std::string_view> availableBackends();

}
