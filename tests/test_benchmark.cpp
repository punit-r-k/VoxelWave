#include "TestSupport.hpp"
#include "benchmark/Benchmark.hpp"

#include <cmath>
#include <sstream>

using voxelwave::test::require;
using voxelwave::test::requireThrows;

int main()
{
    return voxelwave::test::run([] {
        voxelwave::BenchmarkOptions options;
        options.width = 37;
        options.height = 23;
        options.steps = 20;
        options.warmup = 13;
        options.repeats = 2;
        options.runId = "test";
        const auto warmed = voxelwave::runBenchmark(options);
        require(warmed.size() == 2, "One row per requested repeat");
        for (const auto& sample : warmed) {
            require(sample.nominalUpdates == 37 * 23 * 20 && sample.wallSeconds > 0 &&
                    std::isfinite(sample.wallSeconds) && !sample.deviceSeconds &&
                    std::abs(sample.mcups - sample.nominalUpdates / (sample.wallSeconds * 1e6)) < 1e-12,
                    "Nominal update count, MCUPS and timing");
        }
        std::stringstream csv;
        voxelwave::writeBenchmarkCsv(csv, options, warmed);
        std::string row;
        require(static_cast<bool>(std::getline(csv, row)) && row.find("nominal_updates,mcups") != std::string::npos,
                "Benchmark CSV headings");
        for (int i = 0; i < 2; ++i) {
            require(static_cast<bool>(std::getline(csv, row)) && row.find(",true,ok,") != std::string::npos,
                    "Successful benchmark CSV row");
        }
        require(!std::getline(csv, row), "No extra CSV rows");

        options.warmup = 0;
        options.repeats = 1;
        const auto cold = voxelwave::runBenchmark(options).front();
        require(cold.fieldL2 == warmed[0].fieldL2 && cold.fieldL2 == warmed[1].fieldL2 &&
                cold.maxAbs == warmed[0].maxAbs && cold.maxAbs == warmed[1].maxAbs,
                "Warmup and repeats start from the same initial field");
        options.width = 1;
        requireThrows<std::invalid_argument>([&] { voxelwave::runBenchmark(options); }, "Reject width");
        options.width = 37;
        options.steps = 0;
        requireThrows<std::invalid_argument>([&] { voxelwave::runBenchmark(options); }, "Reject steps");
        options.steps = 20;
        options.repeats = 0;
        requireThrows<std::invalid_argument>([&] { voxelwave::runBenchmark(options); }, "Reject repeat");
        options.repeats = 1;
        options.precision = "fp16";
        requireThrows<std::invalid_argument>([&] { voxelwave::runBenchmark(options); }, "Reject precision");
        options.precision = "fp32";
        options.backend = "invalid";
        requireThrows<std::invalid_argument>([&] { voxelwave::runBenchmark(options); }, "Reject backend");
    });
}
