#include "benchmark/Benchmark.hpp"
#include "io/Arguments.hpp"

#include <chrono>
#include <fstream>
#include <iostream>

namespace {

void help()
{
    std::cout << "Usage: voxelwave_bench [--backend serial|openmp|cuda] [--precision fp32|fp64] [--traversal row|column]\n"
                 "       [--width W] [--height H] [--steps N] [--warmup N] [--repeat R]\n"
                 "       [--threads N] [--block-x X] [--block-y Y] [--output FILE.csv]\n"
                 "       [--run-id ID] [--hardware-id ID] [--revision ID]\n"
                 "Defaults: serial, 1024x1024, 1000 steps, 100 warmup, 5 repeats.\n";
}

std::string tag(std::string_view value)
{
    if (value.empty() || value.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-")
                         != std::string_view::npos) {
        throw std::invalid_argument("Metadata IDs allow only letters, digits, underscore, dot and dash");
    }
    return std::string(value);
}

int run(int argc, char* argv[])
{
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        help();
        return 0;
    }
    voxelwave::BenchmarkOptions options;
    options.runId = std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    std::string path;
    bool passedBlockShape = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view key = argv[i];
        if (++i == argc || std::string_view(argv[i]).empty()) {
            throw std::invalid_argument("Missing value or unknown option: " + std::string(key));
        }
        const std::string_view value = argv[i];
        using voxelwave::parseInteger;
        if (key == "--backend") {
            options.backend = value;
        } else if (key == "--precision") {
            options.precision = value;
        } else if (key == "--traversal") {
            options.traversal = value;
        } else if (key == "--width") {
            options.width = parseInteger<int>(value, key);
        } else if (key == "--height") {
            options.height = parseInteger<int>(value, key);
        } else if (key == "--steps") {
            options.steps = parseInteger<std::uint64_t>(value, key);
        } else if (key == "--warmup") {
            options.warmup = parseInteger<std::uint64_t>(value, key);
        } else if (key == "--repeat") {
            options.repeats = parseInteger<int>(value, key);
        } else if (key == "--threads") {
            options.threads = parseInteger<int>(value, key);
            if (options.threads < 1 || options.threads > 256) {
                throw std::invalid_argument("Thread count must be in [1,256]");
            }
        } else if (key == "--block-x") {
            options.blockX = parseInteger<int>(value, key);
            passedBlockShape = true;
        } else if (key == "--block-y") {
            options.blockY = parseInteger<int>(value, key);
            passedBlockShape = true;
        } else if (key == "--output") {
            path = value;
        } else if (key == "--run-id") {
            options.runId = tag(value);
        } else if (key == "--hardware-id") {
            options.hardwareId = tag(value);
        } else if (key == "--revision") {
            options.revision = tag(value);
        } else {
            throw std::invalid_argument("Unknown benchmark flag: " + std::string(key));
        }
    }
    if (passedBlockShape && options.backend != "cuda") {
        throw std::invalid_argument("Block shape flags require the cuda backend");
    }
    const auto samples = voxelwave::runBenchmark(options);
    if (path.empty()) {
        voxelwave::writeBenchmarkCsv(std::cout, options, samples);
        if (!std::cout) {
            throw std::runtime_error("Could not write CSV to stdout");
        }
    } else {
        std::ofstream output(path);
        if (!output) {
            throw std::runtime_error("Could not open benchmark CSV: " + path);
        }
        voxelwave::writeBenchmarkCsv(output, options, samples);
        output.close();
        if (!output) {
            throw std::runtime_error("Could not write benchmark CSV: " + path);
        }
    }
    return 0;
}

}

int main(int argc, char* argv[])
{
    try {
        return run(argc, argv);
    } catch (const std::bad_alloc&) {
        std::cerr << "Unable to allocate benchmark fields. Try a smaller grid.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
    }
    return 1;
}
