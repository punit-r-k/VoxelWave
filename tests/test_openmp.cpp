#include "TestSupport.hpp"
#include "core/ErrorMetrics.hpp"
#include "simulation/BackendFactory.hpp"
#include "simulation/Simulation.hpp"

#include <chrono>
#include <cmath>

using voxelwave::test::require;

namespace {

void compare()
{
    for (const bool driven : {false, true}) {
        voxelwave::Scene scene(65, 37, 1);
        scene.initial = {voxelwave::InitialType::Gaussian, 18, 15, 0.8, 6.0};
        if (driven) {
            scene.sources.push_back({19, 18, voxelwave::SourceType::Sine, 0.02});
            scene.sources.back().directionDegrees = 0.0;
            for (int y = 0; y < 37; ++y) {
                scene.blocks.at(31, y) = 1;
            }
        }
        const auto compiled = voxelwave::compileScene(scene);
        voxelwave::Simulation serial(compiled, voxelwave::makeBackend("serial"));
        std::vector<float> initial, expected, actual;
        serial.snapshot(initial);
        serial.advance(100);
        serial.snapshot(expected);
        for (const int threads : {1, 2, 4}) {
            voxelwave::Simulation parallel(compiled, voxelwave::makeBackend("omp", threads));
            parallel.advance(100);
            parallel.snapshot(actual);
            const auto error = voxelwave::measureError(actual, expected);
            std::cout << "requested=" << threads << " actual=" << parallel.threadCount() << " driven=" << driven
                      << " relative_l2=" << error.relativeL2 << " max_abs=" << error.maxAbs << '\n';
            require(std::string_view(parallel.backendName()) == "omp" &&
                    parallel.threadCount() >= 1 && parallel.threadCount() <= threads, "Actual OpenMP team size");
            require(error.relativeL2 <= 2e-4 && error.maxAbs <= 2e-4, "Serial/OpenMP agreement");
            for (std::size_t i = 0; i < actual.size(); ++i) {
                if (compiled.solid[i]) {
                    require(actual[i] == 0.0f, "OpenMP preserves fixed-zero cells");
                }
            }
            const auto firstRun = actual;
            parallel.reset();
            parallel.snapshot(actual);
            require(parallel.stepIndex() == 0 && actual == initial, "OpenMP returns to initial state");
            parallel.advance(100);
            parallel.snapshot(actual);
            require(actual == firstRun, "OpenMP repeat is deterministic");
        }
    }
    voxelwave::Scene zero(65, 37, 1);
    voxelwave::Simulation parallel(voxelwave::compileScene(zero), voxelwave::makeBackend("omp", 4));
    parallel.advance(100);
    std::vector<float> field;
    parallel.snapshot(field);
    require(field == std::vector<float>(65 * 37), "OpenMP zero fields remain zero");
}

void smoke()
{
    using Clock = std::chrono::steady_clock;
    for (const int size : {256, 1024}) {
        voxelwave::Scene scene(size, size, 1);
        scene.initial = {voxelwave::InitialType::Gaussian, size / 2.0, size / 2.0, 1.0, 13.0};
        const auto compiled = voxelwave::compileScene(scene);
        for (const std::string_view backend : {"serial", "omp"}) {
            voxelwave::Simulation simulation(compiled, voxelwave::makeBackend(backend, backend == "omp" ? 4 : 0));
            simulation.advance(20);
            simulation.reset();
            const auto start = Clock::now();
            simulation.advance(100);
            const double seconds = std::chrono::duration<double>(Clock::now() - start).count();
            std::cout << size << 'x' << size << ' ' << backend << " threads=" << simulation.threadCount()
                      << " wall_ms=" << seconds * 1000 << " mcups=" << size * size * 100 / (1e6 * seconds) << '\n';
        }
    }
}

}

int main(int argc, char* argv[])
{
    if (argc == 2 && std::string_view(argv[1]) == "--smoke") {
        return voxelwave::test::run(smoke);
    }
    return voxelwave::test::run(compare);
}
