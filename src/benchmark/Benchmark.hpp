#pragma once

#include <cstdint>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace voxelwave {

struct BenchmarkOptions {
    std::string backend = "serial";
    std::string precision = "fp32";
    std::string traversal = "row";
    int width = 1024;
    int height = 1024;
    std::uint64_t steps = 1000;
    std::uint64_t warmup = 100;
    int repeats = 5;
    int threads = 0;
    int blockX = 16;
    int blockY = 16;
    std::string runId;
    std::string hardwareId = "unknown";
    std::string revision = "unknown";
};

struct BenchmarkSample {
    int actualThreads;
    double wallSeconds;
    std::optional<double> deviceSeconds;
    double initSeconds;
    double snapshotSeconds;
    std::uint64_t nominalUpdates;
    double mcups;
    double fieldL2;
    double maxAbs;
};

std::vector<BenchmarkSample> runBenchmark(const BenchmarkOptions& options);
void writeBenchmarkCsv(std::ostream& output, const BenchmarkOptions& options,
                       const std::vector<BenchmarkSample>& samples);

}
