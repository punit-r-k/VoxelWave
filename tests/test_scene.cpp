#include "TestSupport.hpp"
#include "io/CsvWriter.hpp"
#include "io/SceneLoader.hpp"
#include "simulation/BackendFactory.hpp"
#include "simulation/Simulation.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>

using voxelwave::test::require;
using voxelwave::test::requireThrows;

namespace {

void verifySources()
{
    voxelwave::WaveSource source;
    source.amplitude = 0.4;
    source.frequencyHz = 100.0;
    require(voxelwave::evaluateSource(source, 0.0) == 0.0, "Sine at step zero");
    require(std::abs(voxelwave::evaluateSource(source, 0.0025) - 0.4) < 1e-15, "Quarter period");
    require(std::abs(voxelwave::evaluateSource(source, 0.005)) < 1e-15, "Half period");
    source.type = voxelwave::SourceType::GaussianTime;
    source.centerTime = 0.003;
    require(voxelwave::evaluateSource(source, source.centerTime) == source.amplitude, "Gaussian peak");

    voxelwave::Scene scene(5, 5, 1);
    source.x = 2;
    source.y = 3;
    source.centerTime = scene.config.dt();
    scene.sources.push_back(source);
    scene.probes.push_back({2, 3, "near,\"source\""});
    voxelwave::Simulation simulation(voxelwave::compileScene(scene), voxelwave::makeBackend("serial"));
    std::vector<float> field;
    simulation.advance(1);
    simulation.snapshot(field);
    require(field[17] == 0.4f && std::count(field.begin(), field.end(), 0.0f) == 24, "Once at n+1");
    const auto first = voxelwave::readProbes(simulation.scene(), field, simulation.stepIndex());
    require(first.step == 1 && first.time == scene.config.dt() && first.values[0] == field[17],
            "Probe samples rotated field");
    simulation.reset();
    simulation.advance(1);
    simulation.snapshot(field);
    require(field[17] == first.values[0], "Repeatable source after reset");
    scene.sources[0].enabled = false;
    voxelwave::Simulation disabled(voxelwave::compileScene(scene), voxelwave::makeBackend("serial"));
    disabled.advance(3);
    disabled.snapshot(field);
    require(std::count(field.begin(), field.end(), 0.0f) == 25, "Disabled source is silent");

    scene.sources[0].type = voxelwave::SourceType::Sine;
    scene.sources[0].frequencyHz = 0.5 / scene.config.dt();
    requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(scene); }, "Reject Nyquist");
    scene.sources[0].frequencyHz = 500;
    scene.sources[0].phaseRad = std::numeric_limits<double>::infinity();
    requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(scene); }, "Reject nonfinite phase");

    voxelwave::ProbeHistory history(2);
    history.record(first);
    history.record({2, scene.config.dt() * 2});
    history.record({3, scene.config.dt() * 3});
    require(history.frames().size() == 2 && history.frames().front().step == 2, "Bounded probe history");
    const std::string tracePath = "test_scene_trace.csv";
    voxelwave::ProbeCsv csv(tracePath);
    csv.write(first, scene.probes);
    csv.finish();
    std::ifstream input(tracePath);
    std::string header, row, extra;
    std::getline(input, header);
    std::getline(input, row);
    require(header == "step,time_s,probe_id,field" && row.find("\"near,\"\"source\"\"\"") != std::string::npos &&
            !std::getline(input, extra), "CSV headers, quoting and row count");
    input.close();
    std::filesystem::remove(tracePath);
}

double directivity(double heading)
{
    voxelwave::Scene scene(321, 321, 1);
    scene.sources.push_back({160, 160, voxelwave::SourceType::Sine, 0.25, 500.0});
    scene.sources.front().directionDegrees = heading;
    auto compiled = voxelwave::compileScene(scene);
    auto taps = voxelwave::compileSourceTaps(compiled);
    require(taps.size() == 2 && taps[0].weight == 0.5 && taps[1].weight == 0.5 &&
            taps[0].delay == 0 && taps[1].delay > 0, "Directed source compiles to two delayed emitters");
    voxelwave::Simulation simulation(compiled, voxelwave::makeBackend("serial"));
    std::vector<float> field;
    double forward = 0.0;
    double behind = 0.0;
    const int sign = heading == 0.0 ? 1 : -1;
    simulation.advance(154);
    for (int step = 154; step < 228; ++step) {
        simulation.advance(1);
        simulation.snapshot(field);
        const double front = field[160 * 321 + 160 + sign * 54];
        const double rear = field[160 * 321 + 160 - sign * 45];
        forward += front * front;
        behind += rear * rear;
    }
    require(forward > 0 && behind > 0, "Both directional probes recorded a signal");
    return std::sqrt(forward / behind);
}

void verifyDirectedSources()
{
    const double right = directivity(0.0);
    const double left = directivity(180.0);
    std::cout << "Directed forward/rear RMS ratios (right, left): " << right << ", " << left << '\n';
    require(right > 2.0 && left > 2.0, "Directed source reinforces the aimed direction");
    require(std::abs(right - left) < 0.01, "Opposite headings mirror the field");

    voxelwave::Scene scene(64, 64, 1);
    scene.sources.push_back({30, 32, voxelwave::SourceType::Sine, 0.25, 500.0});
    scene.sources[0].directionDegrees = 0.0;
    scene.blocks.at(34, 32) = 1;
    requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(scene); }, "Reject an obstructed source pair");
    scene.blocks.at(34, 32) = 0;
    scene.sources[0].x = 60;
    requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(scene); }, "Reject a pair outside the field");
    scene.sources[0].x = 30;
    scene.sources.push_back({39, 32});
    requireThrows<std::invalid_argument>([&] { voxelwave::compileScene(scene); }, "Reject overlapping emitters");

    scene.sources.pop_back();
    scene.sources[0].enabled = false;
    voxelwave::Simulation silent(voxelwave::compileScene(scene), voxelwave::makeBackend("serial"));
    std::vector<float> field;
    silent.advance(50);
    silent.snapshot(field);
    require(std::all_of(field.begin(), field.end(), [](float value) { return value == 0; }),
            "Disabled directed source is silent");
}

void verifyBuiltIns()
{
    for (const auto name : voxelwave::builtInScenes) {
        const auto scene = voxelwave::builtInScene(name);
        voxelwave::Simulation simulation(voxelwave::compileScene(scene), voxelwave::makeBackend("serial"));
        simulation.advance(100);
        std::vector<float> field;
        simulation.snapshot(field);
        for (std::size_t index = 0; index < field.size(); ++index) {
            require(std::isfinite(field[index]), "Each built-in remains finite");
            if (simulation.scene().solid[index] ||
                (name == "reflecting_wall" && index % 512 >= 31 * 8)) {
                require(field[index] == 0.0f, "Walls are zero and full wall isolates the far side");
            }
        }
    }
}

void verifyJson()
{
    if (!voxelwave::jsonAvailable()) {
        std::cout << "JSON checks require VOXELWAVE_ENABLE_JSON\n";
        return;
    }
    const std::string path = "test_scene_roundtrip.json";
    auto original = voxelwave::builtInScene("minecraft_house");
    original.sources.front().directionDegrees = 15.0;
    voxelwave::saveScene(original, path);
    const auto restored = voxelwave::loadScene(path);
    const auto expected = voxelwave::compileScene(original);
    const auto actual = voxelwave::compileScene(restored);
    require(actual.solid == expected.solid && actual.sources.size() == expected.sources.size() &&
            actual.sources[0].amplitude == expected.sources[0].amplitude &&
            actual.sources[0].directionDegrees == expected.sources[0].directionDegrees &&
            actual.probes.size() == expected.probes.size() &&
            actual.probes[2].label == expected.probes[2].label, "JSON roundtrip");
    std::ifstream input(path);
    const std::string valid{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    input.close();

    const auto invalid = [&](const char* from, const char* to) {
        auto broken = valid;
        const auto offset = broken.find(from);
        require(offset != std::string::npos, "Invalid JSON test must alter the document");
        broken.replace(offset, std::string(from).size(), to);
        std::ofstream(path) << broken;
        requireThrows<std::exception>([&] { voxelwave::loadScene(path); }, "Reject invalid scene file");
    };
    invalid("\"version\":1", "\"schema\":1");
    invalid("\"version\":1", "\"version\":9");
    invalid("\"type\":\"wall\"", "\"type\":\"unknown\"");
    invalid("\"x\":7", "\"x\":-1");
    invalid("\"width\":64", "\"width\":99999999");
    invalid("\"version\":1", "\"version\":");
    require(voxelwave::compileScene(restored).solid == expected.solid, "Failed loads preserve existing scene");
    std::filesystem::remove(path);
}

}

int main()
{
    return voxelwave::test::run([] {
        verifySources();
        verifyDirectedSources();
        verifyBuiltIns();
        verifyJson();
    });
}
