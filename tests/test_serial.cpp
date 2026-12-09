#include "TestSupport.hpp"
#include "simulation/SerialBackend.hpp"
#include "simulation/Simulation.hpp"

#include <cmath>
#include <memory>

using voxelwave::test::require;
using voxelwave::test::requireThrows;

int main()
{
    return voxelwave::test::run([] {
        voxelwave::SimulationConfig config{37, 23};
        const auto count = config.cellCount();
        std::vector<std::uint8_t> solid(count);
        std::vector<float> current(count), previous(count), field;
        voxelwave::SerialBackend backend;
        requireThrows<std::invalid_argument>([&] {
            backend.initialize(config, {}, previous, current);
        }, "Reject mismatched mask");
        backend.initialize(config, solid, previous, current);
        for (int step = 0; step < 100; ++step) {
            backend.step({});
        }
        backend.copyCurrent(field);
        require(field == current, "Zero field stays exactly zero");

        const std::size_t center = 11 * 37 + 18;
        solid[center + 37] = 1;
        current[center] = 1.0f;
        previous[center] = 0.5f;
        current[center + 37] = previous[center + 37] = 9.0f;
        current[0] = previous[0] = 8.0f;
        backend.initialize(config, solid, previous, current);
        backend.copyCurrent(field);
        require(field[center + 37] == 0.0f && field[0] == 0.0f, "Mask initialized current");
        backend.step({});
        backend.copyCurrent(field);
        require(field[center] == 0.5f && field[center + 1] == 0.25f, "Hand-computed stencil");
        for (int step = 0; step < 99; ++step) {
            backend.step({});
        }
        backend.copyCurrent(field);
        require(field[center + 37] == 0.0f, "Wall stays fixed");
        for (int y = 0; y < config.height; ++y) {
            for (int x = 0; x < config.width; ++x) {
                if (voxelwave::isBoundary(x, y, config.width, config.height)) {
                    require(field[y * config.width + x] == 0.0f, "Outer edge stays fixed");
                }
            }
        }

        voxelwave::Scene scene(65, 65, 1);
        scene.initial = {voxelwave::InitialType::Gaussian, 32.0, 32.0, 1.0, 4.0};
        voxelwave::Simulation simulation(voxelwave::compileScene(scene),
                                         std::make_unique<voxelwave::SerialBackend>());
        std::vector<float> initial, batched;
        simulation.snapshot(initial);
        require(initial[32 * 65 + 32] == 1.0f, "Gaussian peak at step zero");
        simulation.advance(10);
        simulation.snapshot(field);
        require(std::abs(field[32 * 65 + 32]) > 0.001f, "Nonzero Gaussian after ten steps");
        for (int offset = 1; offset <= 30; ++offset) {
            const float right = field[32 * 65 + 32 + offset];
            const float left = field[32 * 65 + 32 - offset];
            const float down = field[(32 + offset) * 65 + 32];
            require(std::abs(right - left) < 2e-6f && std::abs(right - down) < 2e-6f,
                    "Gaussian preserves reflection and axis symmetry");
        }
        simulation.advance(20);
        simulation.snapshot(batched);
        for (float value : batched) {
            require(std::isfinite(value), "Gaussian field remains finite");
        }
        simulation.reset();
        simulation.snapshot(field);
        require(field == initial && simulation.stepIndex() == 0 && simulation.time() == 0.0,
                "Reset reproduces initial state");
        simulation.advance(30);
        simulation.snapshot(field);
        require(field == batched && simulation.time() == 30 * scene.config.dt(), "Batch invariance");

        voxelwave::Scene minimal(3, 3, 1);
        minimal.initial = {voxelwave::InitialType::Gaussian, 1.0, 1.0};
        voxelwave::Simulation small(voxelwave::compileScene(minimal),
                                    std::make_unique<voxelwave::SerialBackend>());
        small.advance(20);
        small.snapshot(field);
        require(field.size() == 9 && std::isfinite(field[4]), "Minimal grid remains finite");
    });
}
