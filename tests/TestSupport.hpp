#pragma once

#include <exception>
#include <iostream>
#include <stdexcept>

namespace voxelwave::test {

inline void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Error, typename Action>
void requireThrows(Action action, const char* message)
{
    try {
        action();
    } catch (const Error&) {
        return;
    }
    throw std::runtime_error(message);
}

inline int run(void (*test)())
{
    try {
        test();
        std::cout << "PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}

}
