#include "app/AppControls.hpp"
#include "app/Renderer.hpp"
#include "io/SceneLoader.hpp"
#include "simulation/BackendFactory.hpp"
#include "simulation/Simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

class Window {
public:
    Window()
    {
#if defined(__linux__)
        if (std::getenv("DISPLAY") == nullptr && std::getenv("WAYLAND_DISPLAY") == nullptr) {
            throw std::runtime_error("No graphical display available. Set DISPLAY or WAYLAND_DISPLAY.");
        }
#endif
        SetConfigFlags(FLAG_WINDOW_RESIZABLE);
        InitWindow(1440, 900, "VoxelWave");
        if (!IsWindowReady()) {
            throw std::runtime_error("Could not open the Raylib window");
        }
        const int display = GetCurrentMonitor();
        const int width = std::min(1440, GetMonitorWidth(display) - 48);
        const int height = std::min(900, GetMonitorHeight(display) - 80);
        if (width > 0 && height > 0 && (width < 1440 || height < 900)) {
            SetWindowSize(width, height);
        }
        SetWindowMinSize(760, 600);
        SetExitKey(KEY_NULL);
        SetTargetFPS(voxelwave::editorTargetFps);
    }

    ~Window() { CloseWindow(); }
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
};

bool updateMarkers(voxelwave::Scene& scene, voxelwave::AppControls& controls,
                   voxelwave::BlockPosition position)
{
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        return false;
    }
    const auto match = [position](const auto& marker) {
        return marker.x == position.x && marker.y == position.y;
    };
    const bool erase = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    if (controls.tool == voxelwave::Tool::Source) {
        const auto marker = std::find_if(scene.sources.begin(), scene.sources.end(), match);
        if (marker != scene.sources.end()) {
            controls.source = static_cast<std::size_t>(marker - scene.sources.begin());
            if (erase) {
                scene.sources.erase(marker);
            }
            return erase;
        }
        if (!erase && scene.sources.size() < voxelwave::maxSceneMarkers) {
            const double frequency = std::min(500.0, 0.25 / scene.config.dt());
            scene.sources.push_back({position.x, position.y, voxelwave::SourceType::Sine, 0.25, frequency});
            controls.source = scene.sources.size() - 1;
            return true;
        }
    } else {
        const auto marker = std::find_if(scene.probes.begin(), scene.probes.end(), match);
        if (marker != scene.probes.end()) {
            if (erase) {
                scene.probes.erase(marker);
            }
            return erase;
        }
        if (!erase && scene.probes.size() < voxelwave::maxSceneMarkers) {
            unsigned id = 1;
            std::string label;
            do {
                label = "probe_" + std::to_string(id++);
            } while (std::any_of(scene.probes.begin(), scene.probes.end(),
                                 [&](const auto& probe) { return probe.label == label; }));
            scene.probes.push_back({position.x, position.y, label});
            return true;
        }
    }
    return false;
}

bool aimSource(voxelwave::Scene& scene, const voxelwave::AppControls& controls,
               voxelwave::Viewport field, Vector2 mouse)
{
    if (scene.sources.empty()) {
        return false;
    }
    auto& source = scene.sources[std::min(controls.source, scene.sources.size() - 1)];
    if (source.type != voxelwave::SourceType::Sine) {
        return false;
    }
    const auto block = voxelwave::fieldBlockBounds(field, scene, {source.x, source.y});
    const float dx = mouse.x - (block.x + block.width / 2);
    const float dy = mouse.y - (block.y + block.height / 2);
    if (dx * dx + dy * dy < 4.0f) {
        return false;
    }
    constexpr double degreesPerRadian = 57.29577951308232;
    source.directionDegrees = std::atan2(dy, dx) * degreesPerRadian;
    return true;
}

bool tuneSource(voxelwave::Scene& scene, const voxelwave::AppControls& controls,
                const voxelwave::AppActions& actions)
{
    if (scene.sources.empty() || controls.tool != voxelwave::Tool::Source) {
        return false;
    }
    auto& source = scene.sources[std::min(controls.source, scene.sources.size() - 1)];
    const int amplitude = IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT);
    const int frequency = IsKeyPressed(KEY_UP) - IsKeyPressed(KEY_DOWN);
    const int phase = IsKeyPressed(KEY_PERIOD) - IsKeyPressed(KEY_COMMA);
    if (amplitude) {
        source.amplitude = std::clamp(source.amplitude + amplitude * 0.05, -1.0, 1.0);
    }
    bool changedDirection = false;
    if (source.type == voxelwave::SourceType::Sine) {
        if (actions.pointMode || IsKeyPressed(KEY_D)) {
            if (source.directionDegrees) {
                source.directionDegrees.reset();
            } else {
                source.directionDegrees = 0.0;
            }
            changedDirection = true;
        }
        const int turn = std::clamp(actions.turnSource + IsKeyPressed(KEY_E) - IsKeyPressed(KEY_Q), -1, 1);
        if (source.directionDegrees && turn) {
            const double heading = std::fmod(*source.directionDegrees, 360.0);
            source.directionDegrees = std::fmod(heading + 720.0 + 15.0 * turn, 360.0);
            changedDirection = true;
        }
        if (frequency) {
            const double maximum = 0.49 / scene.config.dt();
            source.frequencyHz = std::clamp(source.frequencyHz + frequency * 25, std::min(25.0, maximum), maximum);
        }
        if (phase) {
            source.phaseRad = std::remainder(source.phaseRad + phase * 0.25, 6.283185307179586);
        }
    }
    return changedDirection || amplitude || (source.type == voxelwave::SourceType::Sine && (frequency || phase));
}

bool freeBlock(const voxelwave::Scene& scene, voxelwave::BlockPosition position)
{
    const int k = scene.cellsPerBlock;
    return scene.blocks.at(position.x, position.y) == 0 &&
           !voxelwave::isBoundary(position.x * k + k / 2, position.y * k + k / 2,
                                  scene.config.width, scene.config.height);
}

voxelwave::Scene startupScene(int argc, char* argv[])
{
    if (argc == 1) {
        auto scene = voxelwave::builtInScene("open_space");
        scene.probes.clear();
        return scene;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--scene") {
        return voxelwave::builtInScene(argv[2]);
    }
    if (argc == 3 && std::string_view(argv[1]) == "--scene-file") {
        return voxelwave::loadScene(argv[2]);
    }
    throw std::invalid_argument("Usage: voxelwave_app [--scene NAME | --scene-file FILE.json]");
}

int run(int argc, char* argv[])
{
    auto scene = startupScene(argc, argv);
    auto committedScene = scene;
    Window window;
    const voxelwave::EditorFont font;
    const auto newSimulation = [](const voxelwave::Scene& candidate, std::string_view backend) {
        return std::make_unique<voxelwave::Simulation>(voxelwave::compileScene(candidate),
                                                      voxelwave::makeBackend(backend));
    };
    const auto backends = voxelwave::availableBackends();
    std::size_t backendIndex = 0;
    auto simulation = newSimulation(scene, backends[backendIndex]);
    auto renderer = std::make_unique<voxelwave::Renderer>(scene.config.width, scene.config.height);
    voxelwave::AppControls controls;
    voxelwave::ProbeHistory history(4096);
    std::vector<float> field;
    std::string error;
    std::string notice;
    bool editing = false;
    bool fieldStroke = false;
    int currentCursor = MOUSE_CURSOR_DEFAULT;
    double stepRate = 0.0;
    double playbackRemainder = 0.0;
    double probeRange = voxelwave::initialProbeRange;
    const auto renderField = [&] {
        simulation->snapshot(field);
        renderer->update(field);
        if (!simulation->scene().probes.empty()) {
            const auto frame = voxelwave::readProbes(simulation->scene(), field, simulation->stepIndex());
            for (std::size_t index = 0; index < simulation->scene().probes.size(); ++index) {
                probeRange = voxelwave::expandProbeRange(probeRange, frame.values[index]);
            }
            history.record(frame);
        }
    };
    const auto replace = [&](voxelwave::Scene candidate, std::size_t nextBackend) {
        auto next = newSimulation(candidate, backends[nextBackend]);
        if (candidate.config.width != scene.config.width || candidate.config.height != scene.config.height) {
            auto texture = std::make_unique<voxelwave::Renderer>(candidate.config.width, candidate.config.height);
            renderer = std::move(texture);
        }
        committedScene = candidate;
        backendIndex = nextBackend;
        scene = std::move(candidate);
        simulation = std::move(next);
        history.clear();
        probeRange = voxelwave::initialProbeRange;
        stepRate = 0;
        editing = false;
    };
    renderField();

    while (!WindowShouldClose()) {
        const auto getLayout = [&] {
            return voxelwave::editorLayout(GetScreenWidth(), GetScreenHeight(),
                                           scene.blocks.width(), scene.blocks.height());
        };
        auto layout = getLayout();
        const bool canSwitch = backends.size() > 1;
        const auto actions = voxelwave::readControls(controls, layout, scene, canSwitch, !history.frames().empty());
        const bool escape = IsKeyPressed(KEY_ESCAPE);
        const bool fullscreen = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
        if (escape && !fullscreen) {
            break;
        }
        const bool changingDisplay = actions.fullscreen || (escape && fullscreen);
        if (changingDisplay) {
            ToggleBorderlessWindowed();
            layout = getLayout();
        }
        const auto mouse = GetMousePosition();
        const auto hover = voxelwave::blockAt(layout.field, mouse.x, mouse.y,
                                              scene.blocks.width(), scene.blocks.height());
        const bool paint = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        const bool erase = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
        if ((!paint && !erase) || changingDisplay) {
            fieldStroke = false;
        }
        if (!changingDisplay && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ||
                                 IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))) {
            fieldStroke = !controls.running && hover.has_value();
        }
        try {
            const bool markerTool = controls.tool == voxelwave::Tool::Source || controls.tool == voxelwave::Tool::Probe;
            const bool pulseTool = controls.tool == voxelwave::Tool::Pulse;
            bool aimed = false;
            if (!controls.running && hover) {
                controls.brush = std::clamp(controls.brush + static_cast<int>(GetMouseWheelMove()), 1, 4);
                const bool aim = controls.tool == voxelwave::Tool::Source &&
                                 (controls.aiming || IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT));
                if (fieldStroke && aim) {
                    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        aimed = aimSource(scene, controls, layout.field, mouse);
                        editing |= aimed;
                    } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                        controls.aiming = false;
                    }
                } else if (fieldStroke && pulseTool && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    const auto sample = voxelwave::blockAt(layout.field, mouse.x, mouse.y,
                                                           scene.config.width, scene.config.height);
                    if (sample) {
                        editing |= voxelwave::placeInitialPulse(scene, *sample);
                    }
                } else if (fieldStroke && markerTool && freeBlock(scene, *hover)) {
                    editing |= updateMarkers(scene, controls, *hover);
                } else if (fieldStroke && !markerTool && !pulseTool && (paint || erase)) {
                    editing |= voxelwave::paintBlocks(scene, *hover, controls.brush,
                                                       controls.tool == voxelwave::Tool::Wall && !erase);
                }
            }
            if (!controls.running) {
                editing |= tuneSource(scene, controls, actions);
            }
            if (actions.removePulse) {
                scene.initial.type = voxelwave::InitialType::Zero;
                editing = true;
            }
            if (actions.clear) {
                controls.aiming = false;
                std::fill_n(scene.blocks.data(), scene.blocks.size(), std::uint8_t{});
                scene.sources.clear();
                scene.probes.clear();
                editing = true;
            }
            bool refresh = false;
            if (actions.load) {
                replace(voxelwave::loadScene("voxelwave-scene.json"), backendIndex);
                controls.source = 0;
                controls.aiming = false;
                notice = "Loaded voxelwave-scene.json";
                refresh = true;
            }
            if (actions.switchBackend) {
                controls.running = false;
                controls.aiming = false;
                replace(scene, (backendIndex + 1) % backends.size());
                refresh = true;
            }
            if (editing && (markerTool || pulseTool || actions.removePulse || (!paint && !erase) ||
                            controls.running || actions.step || actions.reset || actions.clear)) {
                replace(scene, backendIndex);
                if (aimed) {
                    controls.aiming = false;
                }
                refresh = true;
            } else if (actions.reset) {
                simulation->reset();
                history.clear();
                probeRange = voxelwave::initialProbeRange;
                stepRate = 0;
                refresh = true;
            }
            if (actions.save) {
                voxelwave::saveScene(scene, "voxelwave-scene.json");
                notice = "Saved voxelwave-scene.json";
                error.clear();
            }
            if (refresh || !controls.running) {
                playbackRemainder = 0.0;
            }
            const int steps = actions.step ? 1 : controls.running
                ? voxelwave::takePreviewSteps(voxelwave::previewStepsPerFrame(scene, controls.batch), playbackRemainder)
                : 0;
            if (steps) {
                const double start = GetTime();
                simulation->advance(steps);
                const double elapsed = GetTime() - start;
                stepRate = elapsed > 0.0 ? steps / elapsed : 0.0;
                refresh = true;
            }
            if (refresh) {
                renderField();
                error.clear();
            }
            if (actions.exportTrace && !history.frames().empty()) {
                voxelwave::ProbeCsv csv("voxelwave-probes.csv");
                for (const auto& frame : history.frames()) {
                    csv.write(frame, simulation->scene().probes);
                }
                csv.finish();
                notice = "Exported voxelwave-probes.csv";
                error.clear();
            }
        } catch (const std::exception& failure) {
            if (editing) {
                scene = committedScene;
                editing = false;
                fieldStroke = false;
            }
            controls.running = false;
            error = failure.what();
        }

        layout = getLayout();
        const auto drawnHover = IsCursorOnScreen()
            ? voxelwave::blockAt(layout.field, mouse.x, mouse.y, scene.blocks.width(), scene.blocks.height())
            : std::nullopt;
        const auto fieldHover = drawnHover && !fieldStroke
            ? voxelwave::fieldObjectAt(layout.field, scene, mouse.x, mouse.y)
            : std::nullopt;
        const int cursor = voxelwave::editorCursor(layout, scene, controls, canSwitch,
                                                  !history.frames().empty(),
                                                  !controls.running && drawnHover.has_value());
        if (currentCursor != cursor) {
            SetMouseCursor(cursor);
            currentCursor = cursor;
        }

        BeginDrawing();
        ClearBackground({12, 19, 30, 255});
        voxelwave::drawHeader(font, IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE));
        const bool markerTool = controls.tool == voxelwave::Tool::Source || controls.tool == voxelwave::Tool::Probe;
        const auto canvas = layout.canvas;
        DrawRectangleRounded({canvas.x, canvas.y, canvas.width, canvas.height}, 0.03f, 10, {17, 27, 40, 255});
        const bool pulseTool = controls.tool == voxelwave::Tool::Pulse;
        renderer->draw(layout.field, scene, controls.running || pulseTool || controls.aiming ? std::nullopt : drawnHover,
                       markerTool ? 1 : controls.brush);
        if (!controls.running && pulseTool && scene.initial.type == voxelwave::InitialType::Gaussian) {
            const auto& fieldView = layout.field;
            const Vector2 center{
                fieldView.x + static_cast<float>((scene.initial.centerX + 0.5) / scene.config.width) * fieldView.width,
                fieldView.y + static_cast<float>((scene.initial.centerY + 0.5) / scene.config.height) * fieldView.height};
            DrawRing(center, 10, 12, 0, 360, 24, GOLD);
        }
        voxelwave::drawFieldLegend(font, layout);
        voxelwave::drawControls(font, layout, controls, simulation->backendName(), canSwitch, scene, history,
                                probeRange, fieldHover ? fieldHover->probe : std::nullopt);
        if (fieldHover) {
            voxelwave::drawFieldHover(font, layout, scene, *fieldHover, mouse);
        }
        const Color statusColor{193, 210, 234, 255};
        const float statusY = layout.footerY + 13;
        const float fontSize = GetScreenWidth() < 1050 ? 13.0f : 15.0f;
        const auto* metrics = TextFormat("%d x %d   |   Step %llu   |   %.2f ms   |   %.2f us/step   |   %d FPS   |   %.0f steps/s",
                                         scene.config.width, scene.config.height,
                                         static_cast<unsigned long long>(simulation->stepIndex()),
                                         simulation->time() * 1000, scene.config.dt() * 1e6, GetFPS(), stepRate);
        font.draw(metrics, 20, statusY, fontSize, statusColor);
        if (!error.empty()) {
            DrawRectangleRec({canvas.x, canvas.y, canvas.width, 38}, {100, 32, 54, 255});
            BeginScissorMode(static_cast<int>(canvas.x), static_cast<int>(canvas.y),
                             static_cast<int>(canvas.width), 38);
            font.draw(error.c_str(), canvas.x + 10, canvas.y + 10, 16, RAYWHITE);
            EndScissorMode();
        }
        if (!notice.empty() && error.empty()) {
            const float noticeWidth = font.width(notice.c_str(), fontSize);
            const float noticeX = GetScreenWidth() - 20 - noticeWidth;
            if (noticeX >= 44 + font.width(metrics, fontSize)) {
                font.draw(notice.c_str(), noticeX, statusY, fontSize, statusColor);
            } else {
                DrawRectangleRec({canvas.x, canvas.y, canvas.width, 36}, {25, 49, 66, 255});
                font.draw(notice.c_str(), canvas.x + 10, canvas.y + 10, 14, statusColor);
            }
        }
        EndDrawing();
    }
    return 0;
}

}

int main(int argc, char* argv[])
{
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << "Usage: voxelwave_app [--scene NAME | --scene-file FILE.json]\n";
        return 0;
    }
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "VoxelWave editor: " << error.what() << '\n';
        return 1;
    }
}
