#include "io/SceneLoader.hpp"

#include <algorithm>
#include <limits>
#include <utility>
#include <stdexcept>

#ifdef VOXELWAVE_HAS_JSON
#include <nlohmann/json.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#endif

namespace voxelwave {
namespace {

void horizontal(Scene& scene, int xFirst, int xLast, int y, std::uint8_t material = 1)
{
    for (int x = xFirst; x <= xLast; ++x) {
        scene.blocks.at(x, y) = material;
    }
}

void vertical(Scene& scene, int x, int yFirst, int yLast)
{
    for (int y = yFirst; y <= yLast; ++y) {
        scene.blocks.at(x, y) = 1;
    }
}

void drive(Scene& scene, int x, int y)
{
    scene.sources.push_back({x, y, SourceType::Sine, 0.25});
}

#ifdef VOXELWAVE_HAS_JSON
using Json = nlohmann::json;
constexpr int sceneFileMaxSamples = 4096;
constexpr std::uintmax_t sceneFileMaxBytes = 2 * 1024 * 1024;

int readInt(const Json& json, const char* key)
{
    const auto& value = json.at(key);
    if (value.is_number_unsigned() && value.get<std::uint64_t>() > std::numeric_limits<int>::max()) {
        throw std::invalid_argument(std::string("Integer out of range: ") + key);
    }
    if (!value.is_number_integer()) {
        throw std::invalid_argument(std::string("Expected integer: ") + key);
    }
    const auto number = value.get<std::int64_t>();
    if (number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max()) {
        throw std::invalid_argument(std::string("Integer out of range: ") + key);
    }
    return static_cast<int>(number);
}

const Json& readArray(const Json& json, const char* key, std::size_t maxSize)
{
    const auto& array = json.at(key);
    if (!array.is_array() || array.size() > maxSize) {
        throw std::invalid_argument(std::string("Invalid array or count: ") + key);
    }
    return array;
}

bool withinFileLimits(const SimulationConfig& config)
{
    return config.width <= sceneFileMaxSamples && config.height <= sceneFileMaxSamples;
}
#endif

}

Scene builtInScene(std::string_view name)
{
    Scene scene;
    if (name == "open_space") {
        scene.initial = {InitialType::Gaussian, 128.0, 255.5, 1.0, 13.0};
        scene.probes = {{36, 32, "receiver"}};
    } else if (name == "reflecting_wall") {
        vertical(scene, 31, 0, 63);
        scene.sources.push_back({16, 32, SourceType::GaussianTime, 0.25});
        scene.probes = {{25, 32, "incident"}, {40, 32, "far_side"}};
    } else if (name == "single_slit" || name == "double_slit") {
        vertical(scene, 31, 0, 63);
        if (name == "single_slit") {
            for (int y = 30; y <= 33; ++y) {
                scene.blocks.at(31, y) = 0;
            }
        } else {
            for (int y = 23; y <= 25; ++y) {
                scene.blocks.at(31, y) = scene.blocks.at(31, y + 15) = 0;
            }
        }
        drive(scene, 16, 32);
        scene.probes = {{43, 32, "center"}, {43, 24, "off_axis"}};
    } else if (name == "minecraft_house") {
        horizontal(scene, 7, 56, 9);
        horizontal(scene, 7, 56, 54);
        vertical(scene, 7, 9, 54);
        vertical(scene, 56, 9, 54);
        vertical(scene, 31, 9, 27);
        vertical(scene, 31, 35, 54);
        horizontal(scene, 32, 56, 42);
        for (int x = 40; x <= 44; ++x) {
            scene.blocks.at(x, 42) = 0;
        }
        drive(scene, 18, 32);
        scene.probes = {{25, 32, "left_room"}, {42, 32, "right_room"}, {45, 47, "back_room"}};
    } else if (name == "underground_tunnel") {
        std::fill_n(scene.blocks.data(), scene.blocks.size(), std::uint8_t{1});
        for (int y = 0; y <= 50; ++y) {
            horizontal(scene, 12, 22, y, 0);
        }
        for (int y = 40; y <= 50; ++y) {
            horizontal(scene, 23, 63, y, 0);
        }
        drive(scene, 17, 20);
        scene.probes = {{17, 37, "before_turn"}, {43, 45, "after_turn"}};
    } else if (name == "directed_source") {
        drive(scene, 31, 32);
        scene.sources.back().directionDegrees = 0.0;
        scene.probes = {{38, 32, "forward"}, {25, 32, "behind"}};
    } else {
        throw std::invalid_argument("Unknown scene: " + std::string(name));
    }
    return scene;
}

bool jsonAvailable() noexcept
{
#ifdef VOXELWAVE_HAS_JSON
    return true;
#else
    return false;
#endif
}

Scene loadScene(const std::string& path)
{
#ifdef VOXELWAVE_HAS_JSON
    const auto fileSize = std::filesystem::file_size(path);
    if (fileSize > sceneFileMaxBytes) {
        throw std::length_error("Scene file exceeds 2 MiB");
    }
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Could not open scene: " + path);
    }
    const auto json = Json::parse(input);
    if (readInt(json, "version") != 1) {
        throw std::invalid_argument("Unsupported scene version");
    }
    const auto& world = json.at("world");
    const int width = readInt(world, "width");
    const int height = readInt(world, "height");
    const int subdivision = readInt(world, "cellsPerBlock");
    if (sampleExtent(width, subdivision) > sceneFileMaxSamples ||
        sampleExtent(height, subdivision) > sceneFileMaxSamples) {
        throw std::length_error("Scene files support at most 4096 samples per axis");
    }
    Scene scene(width, height, subdivision);
    const auto& physics = json.at("physics");
    scene.config.waveSpeed = physics.value("waveSpeed", scene.config.waveSpeed);
    scene.config.cellSize = physics.value("cellSize", scene.config.cellSize);
    scene.config.courant = physics.value("courant", scene.config.courant);
    if (physics.value("boundary", std::string("fixed_zero")) != "fixed_zero") {
        throw std::invalid_argument("Unsupported boundary type");
    }
    const auto& initial = json.at("initial");
    const auto initialType = initial.at("type").get<std::string>();
    if (initialType == "gaussian") {
        scene.initial = {InitialType::Gaussian, initial.at("centerX").get<double>(),
                         initial.at("centerY").get<double>(), initial.value("amplitude", 1.0),
                         initial.value("sigmaCells", 8.0)};
    } else if (initialType != "zero") {
        throw std::invalid_argument("Unknown initial field");
    }
    for (const auto& block : readArray(json, "blocks", scene.blocks.size())) {
        auto& cell = scene.blocks.at(readInt(block, "x"), readInt(block, "y"));
        if (cell != 0 || block.at("type") != "wall") {
            throw std::invalid_argument("Duplicate block or unknown block material");
        }
        cell = 1;
    }
    for (const auto& item : readArray(json, "sources", maxSceneMarkers)) {
        WaveSource source;
        source.x = readInt(item, "x");
        source.y = readInt(item, "y");
        const auto type = item.at("type").get<std::string>();
        if (type == "sine") {
            source.type = SourceType::Sine;
        } else if (type == "gaussian_time") {
            source.type = SourceType::GaussianTime;
        } else {
            throw std::invalid_argument("Unknown source type");
        }
        source.amplitude = item.value("amplitude", source.amplitude);
        source.frequencyHz = item.value("frequencyHz", source.frequencyHz);
        source.phaseRad = item.value("phaseRad", source.phaseRad);
        if (item.contains("directionDegrees")) {
            source.directionDegrees = item.at("directionDegrees").get<double>();
        }
        source.centerTime = item.value("centerTime", source.centerTime);
        source.sigmaTime = item.value("sigmaTime", source.sigmaTime);
        source.enabled = item.value("enabled", source.enabled);
        scene.sources.push_back(source);
    }
    for (const auto& item : readArray(json, "probes", maxSceneMarkers)) {
        scene.probes.push_back({readInt(item, "x"), readInt(item, "y"), item.at("label").get<std::string>()});
    }
    compileScene(scene);
    return scene;
#else
    (void)path;
    throw std::runtime_error("JSON support is unavailable. Configure VOXELWAVE_ENABLE_JSON.");
#endif
}

void saveScene(const Scene& scene, const std::string& path)
{
#ifdef VOXELWAVE_HAS_JSON
    if (!withinFileLimits(scene.config)) {
        throw std::length_error("Scene files support at most 4096 samples per axis");
    }
    compileScene(scene);
    Json json{
        {"version", 1},
        {"world", {{"width", scene.blocks.width()}, {"height", scene.blocks.height()}, {"cellsPerBlock", scene.cellsPerBlock}}},
        {"physics", {{"waveSpeed", scene.config.waveSpeed}, {"cellSize", scene.config.cellSize},
                     {"courant", scene.config.courant}, {"boundary", "fixed_zero"}}},
        {"initial", {{"type", "zero"}}},
        {"blocks", Json::array()}, {"sources", Json::array()}, {"probes", Json::array()}};
    if (scene.initial.type == InitialType::Gaussian) {
        json["initial"] = {{"type", "gaussian"}, {"centerX", scene.initial.centerX}, {"centerY", scene.initial.centerY},
                           {"amplitude", scene.initial.amplitude}, {"sigmaCells", scene.initial.sigmaCells}};
    }
    for (int y = 0; y < scene.blocks.height(); ++y) {
        for (int x = 0; x < scene.blocks.width(); ++x) {
            if (scene.blocks.at(x, y)) {
                json["blocks"].push_back({{"x", x}, {"y", y}, {"type", "wall"}});
            }
        }
    }
    for (const auto& source : scene.sources) {
        Json item{{"x", source.x}, {"y", source.y}, {"amplitude", source.amplitude}, {"enabled", source.enabled}};
        if (source.type == SourceType::Sine) {
            item.update({{"type", "sine"}, {"frequencyHz", source.frequencyHz}, {"phaseRad", source.phaseRad}});
            if (source.directionDegrees) {
                item["directionDegrees"] = *source.directionDegrees;
            }
        } else {
            item.update({{"type", "gaussian_time"}, {"centerTime", source.centerTime}, {"sigmaTime", source.sigmaTime}});
        }
        json["sources"].push_back(std::move(item));
    }
    for (const auto& probe : scene.probes) {
        json["probes"].push_back({{"x", probe.x}, {"y", probe.y}, {"label", probe.label}});
    }
    const auto contents = json.dump() + '\n';
    if (contents.size() > sceneFileMaxBytes) {
        throw std::length_error("Scene file exceeds 2 MiB");
    }
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path staging = path + ".voxelwave-" + std::to_string(suffix);
    if (!std::filesystem::create_directory(staging)) {
        throw std::runtime_error("Could not reserve a temporary scene location");
    }
    const auto temporary = staging / "scene.json";
    std::ofstream output(temporary, std::ios::binary);
    output << contents;
    output.close();
    std::error_code renameError;
    if (output) {
        std::filesystem::rename(temporary, path, renameError);
    }
    std::error_code cleanupError;
    std::filesystem::remove(temporary, cleanupError);
    std::filesystem::remove(staging, cleanupError);
    if (!output || renameError) {
        throw std::runtime_error("Could not replace scene: " + path +
                                 (renameError ? " (" + renameError.message() + ")" : ""));
    }

#else
    (void)scene;
    (void)path;
    throw std::runtime_error("JSON support is unavailable. Configure VOXELWAVE_ENABLE_JSON.");
#endif
}

}
