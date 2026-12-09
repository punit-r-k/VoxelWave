#include "TestSupport.hpp"
#include "core/ErrorMetrics.hpp"
#include "core/Stencil.hpp"
#include "simulation/SerialBackend.hpp"
#include "simulation/Simulation.hpp"

#include <fstream>
#include <iomanip>
#include <limits>
#include <memory>

using voxelwave::test::require;
using voxelwave::test::requireThrows;

namespace {

void testMetrics()
{
    const std::vector<double> measured{2.0, 3.0};
    const auto error = voxelwave::measureError(measured, std::vector<double>{1.0, 1.0});
    require(std::abs(error.relativeL2 - std::sqrt(2.5)) < 1e-14 && error.maxAbs == 2.0,
            "Known error metrics");
    const auto nearZero = voxelwave::measureError(measured, std::vector<double>{0.0, 1e-13});
    require(nearZero.relativeL2 == nearZero.maxAbs, "Near-zero reference uses absolute max error");
    requireThrows<std::domain_error>([&] {
        voxelwave::measureError(measured, std::vector<double>{0.0, std::numeric_limits<double>::quiet_NaN()});
    }, "NaN reference must fail");
}

void verifyStandingMode(std::ostream& csv)
{
    double coarseError = 0.0;
    constexpr double pi = 3.14159265358979323846;
    for (const int size : {65, 129, 257}) {
        const double dx = 1.0 / (size - 1);
        const voxelwave::SimulationConfig config{size, size, 1.0, dx, 0.5};
        const int steps = (size - 1) / 2;
        const double time = steps * config.dt();
        const double omega = pi * std::sqrt(2.0);
        const auto count = config.cellCount();
        voxelwave::FieldState<double> fields(count);
        std::vector<double> expected(count);
        const std::vector<std::uint8_t> solid(count);
        for (int y = 1; y < size - 1; ++y) {
            for (int x = 1; x < size - 1; ++x) {
                const auto index = static_cast<std::size_t>(y) * size + x;
                const double mode = std::sin(pi * x * dx) * std::sin(pi * y * dx);
                fields.currentData()[index] = mode;
                fields.previousData()[index] = mode * std::cos(omega * config.dt());
                expected[index] = mode * std::cos(omega * time);
            }
        }
        for (int step = 0; step < steps; ++step) {
            for (int row = 1; row < size - 1; ++row) {
                voxelwave::updateRow(fields.previous().data(), fields.current().data(), fields.nextData(),
                                     solid.data(), row, size, config.rSquared());
            }
            fields.rotate();
        }
        const auto error = voxelwave::measureError(fields.current(), expected);
        const double ratio = coarseError / error.relativeL2;
        const bool passing = coarseError == 0.0 || (ratio >= 3.2 && ratio <= 4.8);
        csv << "standing_mode,fp64," << size << ',' << size << ',' << dx << ',' << config.dt()
            << ',' << steps << ',' << time << ',' << error.relativeL2 << ',' << error.maxAbs << ',';
        if (coarseError != 0.0) {
            csv << ratio;
            std::cout << "refinement " << size << " ratio=" << ratio << " order=" << std::log2(ratio) << '\n';
        }
        csv << ',' << (passing ? "true" : "false") << '\n';
        require(passing, "Standing mode refinement ratio must be in [3.2,4.8]");
        coarseError = error.relativeL2;
    }
}

double peakStep(const std::vector<float>& trace, int first, int last)
{
    const auto peak = std::max_element(trace.begin() + first, trace.begin() + last + 1);
    const auto index = peak - trace.begin();
    require(index > first && index < last, "Pulse maximum must be inside the probe window");
    const double left = trace[index - 1];
    const double center = trace[index];
    const double right = trace[index + 1];
    return static_cast<double>(index) + 0.5 * (left - right) / (left - 2.0 * center + right);
}

void verifyPropagationSpeed()
{
    const voxelwave::SimulationConfig config{256, 401};
    const auto count = config.cellCount();
    std::vector<std::uint8_t> solid(count);
    std::vector<float> previous(count), current(count), field;
    const auto pulse = [](double distance) {
        return std::abs(distance) < 50.0 ? static_cast<float>(std::exp(-0.5 * distance * distance / 100.0)) : 0.0f;
    };
    for (int y = 1; y < config.height - 1; ++y) {
        for (int x = 1; x < config.width - 1; ++x) {
            const auto index = static_cast<std::size_t>(y) * config.width + x;
            current[index] = pulse(x - 80.0);
            // One time level earlier, a right-traveling pulse was half a cell to the left.
            previous[index] = pulse(x - 79.5);
        }
    }
    voxelwave::SerialBackend backend;
    backend.initialize(config, solid, previous, current);

    std::vector<float> nearProbe, farProbe;
    for (int step = 0; step <= 185; ++step) {
        backend.copyCurrent(field);
        nearProbe.push_back(field[200 * 256 + 110]);
        farProbe.push_back(field[200 * 256 + 160]);
        backend.step({});
    }
    const double nearPeak = peakStep(nearProbe, 35, 85);
    const double farPeak = peakStep(farProbe, 135, 185);
    const double lag = farPeak - nearPeak;
    const double speed = 50.0 * config.cellSize / (lag * config.dt());
    std::cout << "propagation: peak steps " << nearPeak << ", " << farPeak
              << ", lag=" << lag << " steps, speed=" << speed << " m/s\n";
    require(std::abs(speed / config.waveSpeed - 1.0) < 0.05, "Speed must agree within 5%");
}

void verifySuperposition()
{
    voxelwave::Scene scene(65, 49, 1);
    scene.initial = {voxelwave::InitialType::Gaussian, 20.0, 24.0, 0.6, 4.0};
    voxelwave::Simulation first(voxelwave::compileScene(scene), std::make_unique<voxelwave::SerialBackend>());
    scene.initial.centerX = 40.0;
    voxelwave::Simulation second(voxelwave::compileScene(scene), std::make_unique<voxelwave::SerialBackend>());
    std::vector<float> combinedCurrent, other, combinedPrevious;
    first.snapshot(combinedCurrent);
    second.snapshot(other);
    const auto compiled = voxelwave::compileScene(scene);
    const auto count = compiled.config.cellCount();
    for (std::size_t index = 0; index < count; ++index) {
        combinedCurrent[index] += other[index];
    }
    combinedPrevious = combinedCurrent;
    for (int y = 1; y < 48; ++y) {
        for (int x = 1; x < 64; ++x) {
            const auto index = static_cast<std::size_t>(y) * 65 + x;
            combinedPrevious[index] += 0.125f * voxelwave::laplacian(combinedCurrent.data(), index, 65);
        }
    }
    voxelwave::SerialBackend combined;
    combined.initialize(compiled.config, compiled.solid, combinedPrevious, combinedCurrent);
    first.advance(60);
    second.advance(60);
    for (int step = 0; step < 60; ++step) {
        combined.step({});
    }
    std::vector<float> expected, actual;
    first.snapshot(expected);
    second.snapshot(other);
    combined.copyCurrent(actual);
    for (std::size_t index = 0; index < count; ++index) {
        expected[index] += other[index];
    }
    const auto error = voxelwave::measureError(actual, expected);
    std::cout << "superposition: relative_l2=" << error.relativeL2 << " max_abs=" << error.maxAbs << '\n';
    require(error.relativeL2 <= 2e-4 && error.maxAbs <= 2e-4, "FP32 superposition");
}

void verifyWall()
{
    const voxelwave::SimulationConfig config{45, 35};
    const auto count = config.cellCount();
    std::vector<std::uint8_t> solid(count);
    std::vector<float> initial(count), field;
    for (int y = 0; y < config.height; ++y) {
        solid[y * config.width + 22] = 1;
    }
    initial[17 * config.width + 10] = 1.0f;
    voxelwave::SerialBackend backend;
    backend.initialize(config, solid, initial, initial);
    for (int step = 0; step < 100; ++step) {
        backend.step({});
    }
    backend.copyCurrent(field);
    for (int y = 0; y < config.height; ++y) {
        for (int x = 22; x < config.width; ++x) {
            require(field[y * config.width + x] == 0.0f, "Full wall prevents transmission");
        }
    }
}

}

int main(int argc, char* argv[])
{
    try {
        require(argc <= 2, "Usage: test_physics [accuracy.csv]");
        std::ofstream output;
        if (argc == 2) {
            output.open(argv[1]);
            require(static_cast<bool>(output), "Could not open accuracy CSV");
        }
        std::ostream& csv = argc == 2 ? static_cast<std::ostream&>(output) : std::cout;
        csv << std::setprecision(12)
            << "test,precision,width,height,dx,dt,steps,time_s,relative_l2,max_abs,ratio,pass\n";
        testMetrics();
        verifyStandingMode(csv);
        if (output.is_open()) {
            output.close();
            require(static_cast<bool>(output), "Could not write accuracy CSV");
        }
        verifyPropagationSpeed();
        verifySuperposition();
        verifyWall();
        std::cout << "PASS\n";
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
