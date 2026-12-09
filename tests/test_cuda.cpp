#include "TestSupport.hpp"
#include "core/ErrorMetrics.hpp"
#include "simulation/BackendFactory.hpp"
#include "simulation/CudaBackend.hpp"
#include "simulation/Simulation.hpp"

using voxelwave::test::require;

namespace {

void compare(int width, int height, bool driven, int blockX = 16, int blockY = 16)
{
    voxelwave::Scene scene(width, height, 1);
    scene.initial = {voxelwave::InitialType::Gaussian, width / 3.0, height / 2.0, 0.8, 6.0};
    for (int y = 0; y < height; ++y) {
        scene.blocks.at(width / 2, y) = 1;
    }
    if (driven) {
        scene.sources.push_back({width / 4, height / 2, voxelwave::SourceType::Sine, 0.02});
        scene.sources.back().directionDegrees = 0.0;
        scene.sources.push_back({3 * width / 4, height / 2, voxelwave::SourceType::GaussianTime, 0.02});
    }
    const auto compiled = voxelwave::compileScene(scene);
    voxelwave::Simulation serial(compiled, voxelwave::makeBackend("serial"));
    voxelwave::Simulation cuda(compiled, voxelwave::makeBackend("cuda", 0, blockX, blockY));
    std::vector<float> initial, expected, actual;
    serial.snapshot(initial);
    serial.advance(100);
    cuda.advance(40);
    cuda.advance(60);  // A device-resident 100-step run with one final snapshot.
    serial.snapshot(expected);
    cuda.snapshot(actual);
    const auto metrics = voxelwave::measureError(actual, expected);
    const double tolerance = driven ? 1e-3 : 2e-4;
    std::cout << width << 'x' << height << " block=" << blockX << 'x' << blockY << " driven=" << driven << " relative_l2=" << metrics.relativeL2
              << " max_abs=" << metrics.maxAbs << '\n';
    require(metrics.relativeL2 <= tolerance && metrics.maxAbs <= tolerance, "CUDA agrees with serial");
    for (std::size_t i = 0; i < actual.size(); ++i) {
        if (compiled.solid[i]) {
            require(actual[i] == 0.0f, "CUDA wall remains exactly zero");
        }
    }
    const auto first = actual;
    cuda.reset();
    cuda.snapshot(actual);
    require(cuda.stepIndex() == 0 && actual == initial, "CUDA reset restores initial data");
    cuda.advance(100);
    cuda.snapshot(actual);
    require(actual == first, "CUDA repeat result");
}

void exactCases()
{
    voxelwave::CudaBackend backend;
    const voxelwave::SimulationConfig small{5, 5};
    std::vector<std::uint8_t> mask(small.cellCount());
    std::vector<float> previous(small.cellCount()), current(small.cellCount()), field;
    previous[12] = 0.5f;
    current[12] = 1.0f;
    backend.initialize(small, mask, previous, current);
    backend.step({});
    backend.copyCurrent(field);
    require(field[12] == 0.5f && field[13] == 0.25f && field[0] == 0.0f, "Exact CUDA stencil");

    const voxelwave::SimulationConfig resized{37, 23};
    const auto count = resized.cellCount();
    previous.assign(count, 0.0f);
    current = previous;
    backend.initialize(resized, std::vector<std::uint8_t>(count), previous, current);
    for (int i = 0; i < 100; ++i) {
        backend.step({});
    }
    backend.copyCurrent(field);
    require(field == current, "CUDA zero field after resizing and reinitializing");
}

}

int main()
{
    try {
        voxelwave::test::requireThrows<std::invalid_argument>([] {
            voxelwave::CudaBackend invalid(32, 64);
        }, "Oversized block must fail before any CUDA launch");
        std::string reason;
        if (!voxelwave::cudaDeviceAvailable(reason)) {
            std::cout << "SKIP: " << reason << '\n';
            return 77;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return voxelwave::test::run([] {
        int device = 0;
        int driver = 0;
        int runtime = 0;
        cudaDeviceProp properties{};
        voxelwave::cudaCheck(cudaGetDevice(&device), "cudaGetDevice");
        voxelwave::cudaCheck(cudaGetDeviceProperties(&properties, device), "cudaGetDeviceProperties");
        voxelwave::cudaCheck(cudaDriverGetVersion(&driver), "cudaDriverGetVersion");
        voxelwave::cudaCheck(cudaRuntimeGetVersion(&runtime), "cudaRuntimeGetVersion");
        std::cout << properties.name << " capability=" << properties.major << '.' << properties.minor
                  << " driver=" << driver << " runtime=" << runtime << '\n';
        exactCases();
        compare(65, 37, false);
        compare(257, 259, false);
        compare(65, 37, true);
        for (const auto& shape : {std::pair{8, 8}, std::pair{16, 8}, std::pair{16, 16},
                                  std::pair{32, 8}, std::pair{32, 16}}) {
            compare(257, 259, false, shape.first, shape.second);
        }
    });
}
