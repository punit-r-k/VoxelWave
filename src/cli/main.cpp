#include "core/Version.hpp"
#include "io/Arguments.hpp"
#include "io/CsvWriter.hpp"
#include "io/FieldImage.hpp"
#include "io/SceneLoader.hpp"
#include "simulation/BackendFactory.hpp"
#include "simulation/Simulation.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <utility>

namespace {

void printHelp()
{
    std::cout << "VoxelWave " << voxelwave::version()
              << "\nUsage: voxelwave_cli [--help | --version]\n"
                 "       voxelwave_cli [--scene NAME] [--backend NAME] [--threads N] [--steps N]\n"
                 "                     [--width W] [--height H] [--initial gaussian|zero]\n"
                 "                     [--snapshot FILE.ppm] [--output PROBES.csv] [--sample-every N]\n"
                 "Width and height override the open-space sample grid. CSV includes step zero.\n"
                 "Scenes:";
    for (const auto scene : voxelwave::builtInScenes) {
        std::cout << ' ' << scene;
    }
    if (voxelwave::jsonAvailable()) {
        std::cout << "\nJSON: [--scene-file FILE.json] [--save-scene FILE.json]";
    }
    std::cout << '\n';
}

struct Options {
    std::optional<std::string> sceneName;
    std::string sceneFile;
    std::string saveScene;
    std::string backend = "serial";
    int threads = 0;
    std::string snapshot;
    std::string output;
    std::optional<int> width;
    std::optional<int> height;
    std::optional<voxelwave::InitialType> initial;
    std::uint64_t steps = 100;
    std::uint64_t sampleEvery = 1;
};

Options parseOptions(int argc, char* argv[])
{
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view option = argv[i];
        if (++i == argc) {
            throw std::invalid_argument("Missing value or unknown argument: " + std::string(option));
        }
        const std::string_view value = argv[i];
        if (value.empty()) {
            throw std::invalid_argument("Empty value for " + std::string(option));
        }
        if (option == "--scene") {
            options.sceneName = value;
        } else if (option == "--scene-file") {
            options.sceneFile = value;
        } else if (option == "--save-scene") {
            options.saveScene = value;
        } else if (option == "--backend") {
            options.backend = value;
        } else if (option == "--threads") {
            options.threads = voxelwave::parseInteger<int>(value, option);
            if (options.threads < 1 || options.threads > 256) {
                throw std::invalid_argument("Thread count must be in [1,256]");
            }
        } else if (option == "--width") {
            options.width = voxelwave::parseInteger<int>(value, option);
        } else if (option == "--height") {
            options.height = voxelwave::parseInteger<int>(value, option);
        } else if (option == "--steps") {
            options.steps = voxelwave::parseInteger<std::uint64_t>(value, option);
        } else if (option == "--sample-every") {
            options.sampleEvery = voxelwave::parseInteger<std::uint64_t>(value, option);
        } else if (option == "--output") {
            options.output = value;
        } else if (option == "--snapshot") {
            options.snapshot = value;
        } else if (option == "--initial" && value == "zero") {
            options.initial = voxelwave::InitialType::Zero;
        } else if (option == "--initial" && value == "gaussian") {
            options.initial = voxelwave::InitialType::Gaussian;
        } else {
            throw std::invalid_argument("Unknown argument or value: " + std::string(option));
        }
    }
    if (options.sampleEvery == 0) {
        throw std::invalid_argument("Probe sample interval must be positive");
    }
    return options;
}

voxelwave::Scene selectScene(const Options& options)
{
    const std::string name = options.sceneName.value_or("open_space");
    if ((options.width || options.height) && (!options.sceneFile.empty() || name != "open_space")) {
        throw std::invalid_argument("Direct sample dimensions require the built-in open_space scene");
    }
    if (!options.sceneFile.empty() && options.sceneName) {
        throw std::invalid_argument("Choose a built-in scene or a scene file");
    }
    if (options.width || options.height) {
        const int width = options.width.value_or(512);
        const int height = options.height.value_or(512);
        voxelwave::Scene scene(width, height, 1);
        scene.initial = {options.initial.value_or(voxelwave::InitialType::Gaussian),
                         (width - 1) * 0.5, (height - 1) * 0.5, 1.0, 8.0};
        scene.probes = {{std::clamp(width / 2 + width / 8, 1, width - 2), height / 2, "receiver"}};
        return scene;
    }

    auto scene = options.sceneFile.empty() ? voxelwave::builtInScene(name)
                                          : voxelwave::loadScene(options.sceneFile);
    if (options.initial) {
        if (scene.initial.type == voxelwave::InitialType::Zero && *options.initial == voxelwave::InitialType::Gaussian) {
            scene.initial = {*options.initial, (scene.config.width - 1) * 0.5, (scene.config.height - 1) * 0.5};
        } else {
            scene.initial.type = *options.initial;
        }
    }
    return scene;
}

void runSteps(voxelwave::Simulation& simulation, const Options& options, std::vector<float>& field)
{
    if (options.output.empty()) {
        simulation.advance(options.steps);
        return;
    }
    const auto& scene = simulation.scene();
    if (scene.probes.empty()) {
        throw std::invalid_argument("Probe CSV requires a scene with at least one probe");
    }
    voxelwave::ProbeCsv csv(options.output);
    const auto record = [&] {
        simulation.snapshot(field);
        csv.write(voxelwave::readProbes(scene, field, simulation.stepIndex()), scene.probes);
    };
    record();
    while (options.steps - simulation.stepIndex() >= options.sampleEvery) {
        simulation.advance(options.sampleEvery);
        record();
    }
    const auto remaining = options.steps - simulation.stepIndex();
    if (remaining > 0) {
        simulation.advance(remaining);
        record();
    }
    csv.finish();
}

int run(int argc, char* argv[])
{
    if (argc == 1 || (argc == 2 && std::string_view(argv[1]) == "--help")) {
        printHelp();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--version") {
        std::cout << "VoxelWave " << voxelwave::version() << '\n';
        return 0;
    }

    const auto options = parseOptions(argc, argv);
    const auto scene = selectScene(options);
    auto backend = voxelwave::makeBackend(options.backend, options.threads);
    voxelwave::Simulation simulation(voxelwave::compileScene(scene), std::move(backend));
    if (!options.saveScene.empty()) {
        voxelwave::saveScene(scene, options.saveScene);
    }
    for (const auto& source : scene.sources) {
        if (voxelwave::underResolved(source, scene.config)) {
            std::cerr << "Warning: a source wavelength spans fewer than 10 cells.\n";
        }
    }
    std::vector<float> field;
    runSteps(simulation, options, field);
    if (!options.snapshot.empty()) {
        simulation.snapshot(field);
        voxelwave::writePpm(options.snapshot, scene.config.width, scene.config.height, field);
    }
    std::cout << simulation.backendName() << ' ' << scene.config.width << 'x' << scene.config.height
              << " step=" << simulation.stepIndex()
              << " time_s=" << std::setprecision(std::numeric_limits<double>::max_digits10) << simulation.time()
              << " threads=" << simulation.threadCount() << '\n';
    return 0;
}

}

int main(int argc, char* argv[])
{
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\nUse --help for usage.\n";
        return 1;
    }
}
