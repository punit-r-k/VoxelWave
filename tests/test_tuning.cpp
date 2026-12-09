#include "TestSupport.hpp"
#include "core/ErrorMetrics.hpp"
#include "simulation/SerialBackend.hpp"

#include <fstream>
#include <iomanip>

using voxelwave::test::require;

namespace {

void verifyTraversal()
{
    const voxelwave::SimulationConfig config{37, 23};
    const auto count = config.cellCount();
    std::vector<std::uint8_t> solid(count);
    std::vector<float> initial(count), rowField, columnField;
    initial[5 * 37 + 20] = 0.75f;
    solid[5 * 37 + 22] = 1;
    voxelwave::SerialBackend row, column(voxelwave::Traversal::Column);
    row.initialize(config, solid, initial, initial);
    column.initialize(config, solid, initial, initial);
    for (int step = 0; step < 100; ++step) {
        row.step({});
        column.step({});
    }
    row.copyCurrent(rowField);
    column.copyCurrent(columnField);
    require(rowField == columnField, "Row and column traversals agree exactly on a rectangular grid");
}

template <typename Real>
voxelwave::ErrorMetrics analyticError(int size)
{
    constexpr double pi = 3.14159265358979323846;
    const double omega = pi * std::sqrt(2.0);
    const voxelwave::SimulationConfig config{size, size, 1.0, 1.0 / (size - 1), 0.5};
    const int steps = (size - 1) / 2;
    const auto count = config.cellCount();
    std::vector<Real> current(count), previous(count), actual;
    std::vector<double> expected(count);
    for (int y = 1; y < size - 1; ++y) {
        for (int x = 1; x < size - 1; ++x) {
            const auto index = static_cast<std::size_t>(y) * size + x;
            const double mode = std::sin(pi * x * config.cellSize) * std::sin(pi * y * config.cellSize);
            current[index] = static_cast<Real>(mode);
            previous[index] = static_cast<Real>(mode * std::cos(omega * config.dt()));
            expected[index] = mode * std::cos(omega * config.dt() * steps);
        }
    }
    voxelwave::CpuFields<Real> fields;
    fields.initialize(config, std::vector<std::uint8_t>(count), previous, current);
    for (int step = 0; step < steps; ++step) {
        fields.stepSerial({});
    }
    fields.copyCurrent(actual);
    return voxelwave::measureError(actual, expected);
}

}

int main(int argc, char* argv[])
{
    try {
        verifyTraversal();
        std::ofstream file;
        if (argc == 2) {
            file.open(argv[1]);
            require(static_cast<bool>(file), "Could not open precision accuracy CSV");
        }
        std::ostream& output = argc == 2 ? static_cast<std::ostream&>(file) : std::cout;
        output << std::setprecision(12) << "precision,width,height,steps,time_s,relative_l2,max_abs,field_bytes\n";
        for (const int size : {65, 129, 257}) {
            const auto fp32 = analyticError<float>(size);
            const auto fp64 = analyticError<double>(size);
            const auto row = [&](const char* precision, voxelwave::ErrorMetrics error, unsigned bytesPerCell) {
                output << precision << ',' << size << ',' << size << ',' << (size - 1) / 2 << ",0.25,"
                       << error.relativeL2 << ',' << error.maxAbs << ',' << size * size * bytesPerCell << '\n';
            };
            row("fp32", fp32, 3 * sizeof(float) + sizeof(std::uint8_t));
            row("fp64", fp64, 3 * sizeof(double) + sizeof(std::uint8_t));
            require(fp32.relativeL2 < 2e-4 && fp32.maxAbs < 2e-4 &&
                    fp64.relativeL2 < 2e-4 && fp64.maxAbs < 2e-4, "Both precisions agree with the analytical mode");
        }
        if (file.is_open()) {
            file.close();
            require(static_cast<bool>(file), "Could not finish precision CSV");
        }
        std::cout << "PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
