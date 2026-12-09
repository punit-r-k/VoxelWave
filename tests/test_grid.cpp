#include "TestSupport.hpp"
#include "core/FieldState.hpp"
#include "core/Scene.hpp"

#include <cmath>
#include <limits>

using voxelwave::test::require;
using voxelwave::test::requireThrows;

int main()
{
    return voxelwave::test::run([] {
        voxelwave::Grid<float> grid(4, 3);
        require(grid.size() == 12 && grid.at(3, 2) == 0, "Grid shape and default value");
        grid.at(3, 2) = 7.0f;
        const auto& view = grid;
        require(view.data()[11] == 7.0f && view.at(3, 2) == 7.0f, "Row-major const access");
        requireThrows<std::out_of_range>([&] { grid.at(-1, 0); }, "Negative x");
        requireThrows<std::out_of_range>([&] { grid.at(0, -1); }, "Negative y");
        requireThrows<std::out_of_range>([&] { grid.at(4, 0); }, "x outside grid");
        requireThrows<std::out_of_range>([&] { grid.at(0, 3); }, "y outside grid");
        requireThrows<std::invalid_argument>([] { voxelwave::Grid<float> bad(0, 3); }, "Zero width");
        requireThrows<std::invalid_argument>([] { voxelwave::Grid<float> bad(4, -1); }, "Negative height");
        requireThrows<std::length_error>([] {
            voxelwave::checkedProduct(std::numeric_limits<std::size_t>::max(), 2);
        }, "Overflow before allocation");
        requireThrows<std::length_error>([] {
            voxelwave::SimulationConfig config{std::numeric_limits<int>::max(), std::numeric_limits<int>::max()};
            config.validate();
        }, "Oversized simulation before allocation");

        voxelwave::Scene scene;
        scene.blocks.at(2, 3) = 1;
        scene.probes.push_back({2, 4, "receiver"});
        auto compiled = voxelwave::compileScene(scene);
        require(compiled.config.width == 512 && compiled.config.height == 512, "Default subdivision");
        require(std::abs(compiled.config.dt() - 2.91545e-5) < 1e-10, "Default time step");
        require(compiled.probes[0].x == 20 && compiled.probes[0].y == 36, "Block center mapping");
        for (int y = 23; y <= 32; ++y) {
            for (int x = 15; x <= 24; ++x) {
                require(compiled.solid[y * 512 + x] == (x >= 16 && x <= 23 && y >= 24 && y <= 31),
                        "Wall covers exactly its block samples");
            }
        }
        scene.blocks.at(2, 3) = 0;
        scene.sources.push_back({2, 3});
        compiled = voxelwave::compileScene(scene);
        require(compiled.sources[0].x == 20 && compiled.sources[0].y == 28, "Source center");
        scene.sources.push_back(scene.sources.front());
        requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(scene); }, "Duplicate source");
        scene.sources.pop_back();
        scene.blocks.at(2, 3) = 1;
        requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(scene); }, "Source inside wall");
        scene.blocks.at(2, 3) = 0;
        scene.blocks.at(2, 4) = 1;
        requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(scene); }, "Probe inside wall");
        voxelwave::Scene rectangular(5, 4, 1);
        require(voxelwave::compileScene(rectangular).solid[18] == 1, "Rectangular outer boundary");
        rectangular.sources.push_back({0, 1});
        requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(rectangular); }, "Boundary source");
        rectangular.sources.clear();
        rectangular.probes.push_back({5, 1, ""});
        requireThrows<std::out_of_range>([&] { voxelwave::compileScene(rectangular); }, "Probe outside");
        rectangular.probes.clear();
        rectangular.config.width = 6;
        requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(rectangular); }, "Incompatible dimensions");

        for (double invalid : {0.8, std::numeric_limits<double>::quiet_NaN(),
                               std::numeric_limits<double>::infinity()}) {
            auto config = scene.config;
            config.courant = invalid;
            requireThrows<std::invalid_argument>([&] { config.validate(); }, "Invalid Courant number");
        }
        auto config = scene.config;
        config.waveSpeed = 0;
        requireThrows<std::invalid_argument>([&] { config.validate(); }, "Zero speed");

        voxelwave::FieldState<float> state(4);
        const auto* previous = state.previous().data();
        const auto* current = state.current().data();
        const auto* next = state.next().data();
        state.nextData()[2] = 3.0f;
        state.rotate();
        require(state.previous().data() == current && state.current().data() == next &&
                state.next().data() == previous && state.current()[2] == 3.0f, "Storage rotation");
        state.reset();
        require(state.current()[2] == 0.0f, "Reset clears rotated storage");
    });
}
