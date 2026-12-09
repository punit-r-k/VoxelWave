#pragma once

#include <charconv>
#include <stdexcept>
#include <string>
#include <string_view>

namespace voxelwave {

template <typename Integer>
Integer parseInteger(std::string_view text, std::string_view option)
{
    Integer value{};
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) {
        throw std::invalid_argument("Invalid integer for " + std::string(option));
    }
    return value;
}

}
