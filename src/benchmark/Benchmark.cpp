#include "benchmark/Benchmark.hpp"

#include "core/InitialFields.hpp"
#include "simulation/BackendFactory.hpp"
#include "simulation/SerialBackend.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>

namespace voxelwave {
namespace {

using Clock = std::chrono::steady_clock;

double elapsed(Clock::time_point start)
{
    return std::chrono::duration<double>(Clock::now() - start).count();
}

void checkMemory(std::size_t count)
{
    // Budget retained initialization, old fields and the replacement allocation on reset.
    const std::size_t bytes = checkedProduct(count, 64);
#ifdef __linux__
    std::ifstream info("/proc/meminfo");
    for (std::string key; info >> key;) {
        if (key == "MemAvailable:") {
            std::size_t kib = 0;
            if (info >> kib && bytes / 1024 > kib / 2) {
                throw std::length_error("Grid exceeds half of currently available host memory; try a smaller grid");
            }
            return;
        }
        info.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
#endif
    if (bytes > (std::size_t{1} << 30)) {
        throw std::length_error("Grid exceeds the 1 GiB fallback memory budget; try a smaller grid");
    }
}

void checkOptions(const BenchmarkOptions& options, const SimulationConfig& config)
{
    config.validate();
    if (options.steps == 0 || options.repeats < 1 || options.repeats > 1000) {
        throw std::invalid_argument("Steps must be positive and repeats must be in [1,1000]");
    }
    if (options.precision != "fp32" && options.precision != "fp64") {
        throw std::invalid_argument("Unsupported benchmark precision: " + options.precision);
    }
    if (options.traversal != "row" && options.traversal != "column") {
        throw std::invalid_argument("Traversal must be row or column");
    }
    if (options.backend != "serial" && (options.traversal != "row" || options.precision != "fp32")) {
        throw std::invalid_argument("Column traversal and FP64 require the serial backend");
    }
    if (options.steps > std::numeric_limits<std::uint64_t>::max() / config.cellCount()) {
        throw std::overflow_error("Nominal update count overflow");
    }
    checkMemory(config.cellCount());
}

template <typename Backend>
void advance(Backend& backend, std::uint64_t steps)
{
    const std::vector<SourceIncrement> noSources;
    for (std::uint64_t step = 0; step < steps; ++step) {
        backend.step(noSources);
    }
}

class SerialDouble : public CpuFields<double> {
public:
    explicit SerialDouble(Traversal traversal) : traversal_(traversal) {}
    void step(const std::vector<SourceIncrement>& sources) { stepSerial(sources, traversal_); }
    void synchronize() {}
    void beginDeviceTiming() {}
    void endDeviceTiming() {}
    std::optional<double> deviceSeconds() { return std::nullopt; }
    int threadCount() const noexcept { return 1; }

private:
    Traversal traversal_;
};

template <typename Real, typename Backend>
std::vector<BenchmarkSample> measure(Backend& backend, const BenchmarkOptions& options,
                                     const SimulationConfig& config)
{
    Scene scene(config.width, config.height, 1);
    scene.initial = {InitialType::Gaussian, (config.width - 1) * 0.5,
                     (config.height - 1) * 0.5, 1.0, 13.0};
    const auto compiled = compileScene(scene);
    const auto initial = makeInitialFields<Real>(compiled);
    const auto reset = [&] {
        backend.initialize(config, compiled.solid, initial.previous, initial.current);
        backend.synchronize();
    };
    const auto updates = static_cast<std::uint64_t>(config.cellCount()) * options.steps;
    std::vector<BenchmarkSample> samples;
    samples.reserve(options.repeats);
    std::vector<Real> field(config.cellCount());
    for (int repeat = 0; repeat < options.repeats; ++repeat) {
        if (options.warmup > 0) {
            reset();
            advance(backend, options.warmup);
            backend.synchronize();
        }
        const auto initStart = Clock::now();
        reset();
        const double initSeconds = elapsed(initStart);

        backend.beginDeviceTiming();
        const auto computeStart = Clock::now();
        advance(backend, options.steps);
        backend.endDeviceTiming();
        backend.synchronize();
        const double wallSeconds = elapsed(computeStart);
        const auto deviceSeconds = backend.deviceSeconds();

        const auto snapshotStart = Clock::now();
        backend.copyCurrent(field);
        const double snapshotSeconds = elapsed(snapshotStart);

        double sumSquared = 0.0;
        double maxAbs = 0.0;
        for (const double value : field) {
            sumSquared += value * value;
            maxAbs = std::max(maxAbs, std::abs(value));
        }
        if (!std::isfinite(sumSquared) || sumSquared <= 0.0 || !std::isfinite(wallSeconds) ||
            wallSeconds <= 0.0 || (deviceSeconds && (!std::isfinite(*deviceSeconds) || *deviceSeconds <= 0.0))) {
            throw std::runtime_error("Invalid field norm or benchmark timing");
        }
        samples.push_back({backend.threadCount(), wallSeconds, deviceSeconds, initSeconds, snapshotSeconds,
                           updates, static_cast<double>(updates) / (wallSeconds * 1e6), std::sqrt(sumSquared), maxAbs});
    }
    return samples;
}

}

std::vector<BenchmarkSample> runBenchmark(const BenchmarkOptions& options)
{
    const SimulationConfig config{options.width, options.height};
    checkOptions(options, config);
    const auto traversal = options.traversal == "column" ? Traversal::Column : Traversal::Row;
    if (options.precision == "fp64") {
        if (options.threads != 0 || options.blockX != 16 || options.blockY != 16) {
            throw std::invalid_argument("FP64 serial does not accept thread or block options");
        }
        SerialDouble backend(traversal);
        return measure<double>(backend, options, config);
    }
    if (traversal == Traversal::Column) {
        if (options.threads != 0 || options.blockX != 16 || options.blockY != 16) {
            throw std::invalid_argument("Serial column traversal does not accept thread or block options");
        }
        SerialBackend backend(traversal);
        return measure<float>(backend, options, config);
    }
    const auto backendName = options.backend == "openmp" ? "omp" : options.backend;
    auto backend = makeBackend(backendName, options.threads, options.blockX, options.blockY);
    return measure<float>(*backend, options, config);
}

void writeBenchmarkCsv(std::ostream& output, const BenchmarkOptions& options,
                       const std::vector<BenchmarkSample>& samples)
{
    output.imbue(std::locale::classic());
    output << "run_id,scenario,backend,precision,width,height,steps,warmup,repeat_index,threads_requested,"
              "threads_actual,block_x,block_y,wall_seconds,device_seconds,init_seconds,snapshot_seconds,"
              "nominal_updates,mcups,field_l2,max_abs,valid,status,hardware_id,revision\n"
           << std::setprecision(std::numeric_limits<double>::max_digits10);
    const bool openmp = options.backend == "openmp" || options.backend == "omp";
    const bool cuda = options.backend == "cuda";
    for (std::size_t index = 0; index < samples.size(); ++index) {
        const auto& row = samples[index];
        output << options.runId
               << (options.traversal == "column" ? ",free_gaussian_column," : ",free_gaussian,") << (openmp ? "openmp" : options.backend) << ','
               << options.precision << ',' << options.width << ',' << options.height << ','
               << options.steps << ',' << options.warmup << ',' << index + 1 << ',';
        if (openmp && options.threads > 0) {
            output << options.threads;
        }
        output << ',';
        if (!cuda) {
            output << row.actualThreads;
        }
        output << ',';
        if (cuda) {
            output << options.blockX << ',' << options.blockY;
        } else {
            output << ',';
        }
        output << ',' << row.wallSeconds << ',';
        if (row.deviceSeconds) {
            output << *row.deviceSeconds;
        }
        output << ',' << row.initSeconds << ',' << row.snapshotSeconds << ',' << row.nominalUpdates
               << ',' << row.mcups << ',' << row.fieldL2 << ',' << row.maxAbs << ",true,ok,"
               << options.hardwareId << ',' << options.revision << '\n';
    }
}

}
