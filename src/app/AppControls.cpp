#include "app/AppControls.hpp"

#include "app/Renderer.hpp"
#include "io/SceneLoader.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace voxelwave {
namespace {

constexpr Color ink{236, 242, 251, 255};
constexpr Color muted{169, 185, 206, 255};
constexpr Color line{54, 73, 96, 255};
constexpr Color accent{255, 190, 106, 255};
constexpr Color panel{22, 32, 47, 255};
constexpr Color chart{13, 22, 34, 255};

enum class Button {
    Run, Step, Reset, Clear, Wall, Erase, Source, Probe, Backend, Export, Save, Load,
    Pulse, RemovePulse, Aim, Point, RotateLeft, RotateRight
};

const WaveSource* selectedSource(const Scene& scene, const AppControls& controls)
{
    if (controls.tool != Tool::Source || scene.sources.empty()) {
        return nullptr;
    }
    return &scene.sources[std::min(controls.source, scene.sources.size() - 1)];
}

Rectangle fullScreenBounds()
{
    return {static_cast<float>(GetScreenWidth() - 206), 14, 190, 40};
}

Rectangle buttonBounds(Button button, const EditorLayout& layout)
{
    const float scale = layout.scale;
    const auto side = layout.sidebar;
    const float x = side.x + 16 * scale;
    const float width = side.width - 32 * scale;
    const float gap = 9 * scale;
    const int index = static_cast<int>(button);
    if (index < 8) {
        const float half = (width - gap) / 2;
        constexpr int rowStarts[] = {79, 128, 207, 256};
        return {x + (index % 2) * (half + gap), side.y + rowStarts[index / 2] * scale,
                half, 41 * scale};
    }
    if (button == Button::Backend) {
        return {x + width * 0.46f, side.y + 15 * scale, width * 0.54f, 35 * scale};
    }
    if (button == Button::Pulse || button == Button::RemovePulse) {
        const float half = (width - gap) / 2;
        return {x + (button == Button::RemovePulse ? half + gap : 0),
                side.y + 303 * scale, half, 36 * scale};
    }
    if (button >= Button::Aim) {
        const float part = (width - 3 * gap) / 4;
        return {x + (index - static_cast<int>(Button::Aim)) * (part + gap),
                side.y + 402 * scale, part, 32 * scale};
    }
    const float y = side.y + side.height - 48 * scale;
    if (!jsonAvailable()) {
        return {x, y, width, 35 * scale};
    }
    const float part = (width - 2 * gap) / 3;
    return {x + (index - static_cast<int>(Button::Export)) * (part + gap), y, part, 35 * scale};
}

bool clicked(Rectangle bounds)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), bounds);
}

void drawButton(const EditorFont& font, Rectangle bounds, const char* label, const char* key,
                float scale, bool selected = false, bool enabled = true, bool primary = false)
{
    const bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);
    const Color fill = primary && enabled ? Color{255, 187, 104, 255}
                     : selected ? Color{68, 49, 34, 255}
                     : hovered ? Color{41, 58, 80, 255} : Color{28, 42, 60, 255};
    const Color foreground = primary && enabled ? Color{30, 29, 29, 255}
                           : selected ? accent : enabled ? ink : muted;
    DrawRectangleRounded(bounds, 0.22f, 8, fill);
    DrawRectangleRoundedLinesEx(bounds, 0.22f, 8, 1, selected || hovered ? accent : line);

    const float padding = 10 * scale;
    const float keySize = std::max(10.0f, 12 * scale);
    const float keyWidth = *key ? font.width(key, keySize) + 10 * scale : 0;
    float textSize = std::max(14.0f, 17 * scale);
    const float available = bounds.width - 2 * padding - keyWidth - (keyWidth > 0 ? 6 * scale : 0);
    const float measured = font.width(label, textSize);
    if (measured > available) {
        textSize *= available / measured;
    }
    font.draw(label, bounds.x + padding, bounds.y + (bounds.height - textSize) / 2, textSize, foreground);
    if (keyWidth > 0) {
        const float keyX = bounds.x + bounds.width - padding - keyWidth;
        DrawRectangleRounded({keyX, bounds.y + (bounds.height - 21 * scale) / 2, keyWidth, 21 * scale},
                             0.25f, 6, primary && enabled ? Color{232, 155, 76, 255} : chart);
        font.draw(key, keyX + 5 * scale, bounds.y + (bounds.height - keySize) / 2, keySize, foreground);
    }
}

const char* backendLabel(const char* backend)
{
    const std::string_view name(backend);
    if (name == "omp") {
        return "OpenMP";
    }
    return name == "cuda" ? "CUDA" : "Serial";
}

void drawTrace(const EditorFont& font, const EditorLayout& layout, float x, float width,
               const Scene& scene, const ProbeHistory& history, double range,
               std::optional<std::size_t> hoveredProbe)
{
    const float scale = layout.scale;
    const float y = layout.sidebar.y + 452 * scale;
    const float chartY = y + 46 * scale;
    const float chartX = x + 53 * scale;
    const float chartWidth = width - 53 * scale;
    const float chartHeight = layout.sidebar.y + layout.sidebar.height - chartY - 103 * scale;
    font.draw("Probe signals", x, y, 21 * scale, ink);
    font.draw("Normalized amplitude over time", x, y + 25 * scale, 13 * scale, muted);
    DrawRectangleRounded({chartX, chartY, chartWidth, chartHeight}, 0.12f, 8, chart);

    const auto& frames = history.frames();
    if (scene.probes.empty() || frames.size() < 2) {
        font.draw(scene.probes.empty() ? "Add a probe on the field" : "Run or step to see a signal",
                  chartX + 10 * scale, chartY + 12 * scale, 14 * scale, muted);
        return;
    }
    const std::size_t first = frames.size() > 240 ? frames.size() - 240 : 0;
    const double start = frames[first].time;
    const double duration = frames.back().time - start;
    if (duration <= 0) {
        return;
    }
    DrawLineV({chartX, chartY + chartHeight / 2}, {chartX + chartWidth, chartY + chartHeight / 2}, line);
    font.draw(TextFormat("%.3g", range), x, chartY, 11 * scale, muted);
    font.draw(TextFormat("%.3g", -range), x, chartY + chartHeight - 11 * scale, 11 * scale, muted);
    font.draw(TextFormat("%.1f", start * 1000), chartX, chartY + chartHeight + 4 * scale, 11 * scale, muted);
    const char* end = TextFormat("%.1f ms", frames.back().time * 1000);
    font.draw(end, chartX + chartWidth - font.width(end, 11 * scale), chartY + chartHeight + 4 * scale,
              11 * scale, muted);

    const auto drawProbe = [&](std::size_t probe) {
        const bool highlighted = hoveredProbe == probe;
        const Color color = probeColor(probe);
        const auto point = [&](const ProbeFrame& frame) {
            return Vector2{chartX + static_cast<float>((frame.time - start) / duration) * chartWidth,
                           chartY + static_cast<float>(1.0 - frame.values[probe] / range) * chartHeight * 0.5f};
        };
        for (std::size_t frame = first + 1; frame < frames.size(); ++frame) {
            if (std::isfinite(frames[frame - 1].values[probe]) && std::isfinite(frames[frame].values[probe])) {
                DrawLineEx(point(frames[frame - 1]), point(frames[frame]),
                           (highlighted ? 3.0f : 1.5f) * scale, color);
            }
        }
        if (probe < 4) {
            auto label = scene.probes[probe].label.substr(0, 18);
            std::replace(label.begin(), label.end(), '_', ' ');
            const float legendX = x + (probe % 2) * width / 2;
            const float legendY = chartY + chartHeight + (21 + (probe / 2) * 15) * scale;
            if (highlighted) {
                DrawRectangleRounded({legendX - 3 * scale, legendY - 2 * scale,
                                      width / 2 - 6 * scale, 15 * scale}, 0.25f, 6, Fade(color, 0.22f));
            }
            DrawCircleV({legendX + 4 * scale, legendY + 6 * scale}, 3.5f * scale, color);
            font.draw(label.c_str(), legendX + 14 * scale, legendY, 12 * scale, ink);
        }
    };
    for (std::size_t probe = 0; probe < scene.probes.size(); ++probe) {
        if (hoveredProbe != probe) {
            drawProbe(probe);
        }
    }
    if (hoveredProbe) {
        drawProbe(*hoveredProbe);
    }
}

}

EditorFont::EditorFont()
{
    const std::string path = std::string(GetApplicationDirectory()) + "DejaVuSans.ttf";
    font_ = FileExists(path.c_str()) ? LoadFontEx(path.c_str(), 56, nullptr, 0) : GetFontDefault();
    if (font_.texture.id != GetFontDefault().texture.id) {
        SetTextureFilter(font_.texture, TEXTURE_FILTER_BILINEAR);
    }
}

EditorFont::~EditorFont()
{
    if (font_.texture.id != GetFontDefault().texture.id) {
        UnloadFont(font_);
    }
}

void EditorFont::draw(const char* label, float x, float y, float size, Color color) const
{
    DrawTextEx(font_, label, {x, y}, std::max(10.0f, size), 0.5f, color);
}

float EditorFont::width(const char* label, float size) const
{
    return MeasureTextEx(font_, label, std::max(10.0f, size), 0.5f).x;
}

AppActions readControls(AppControls& controls, const EditorLayout& layout, const Scene& scene,
                        bool canSwitch, bool hasTrace)
{
    const auto press = [&](Button button) { return clicked(buttonBounds(button, layout)); };
    if (IsKeyPressed(KEY_SPACE) || press(Button::Run)) {
        controls.running = !controls.running;
    }
    const auto previousTool = controls.tool;
    constexpr int toolKeys[] = {KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR};
    for (int index = 0; index < 4; ++index) {
        if (IsKeyPressed(toolKeys[index]) || press(static_cast<Button>(static_cast<int>(Button::Wall) + index))) {
            controls.tool = static_cast<Tool>(index);
        }
    }
    if (!controls.running && (IsKeyPressed(KEY_FIVE) || press(Button::Pulse))) {
        controls.tool = Tool::Pulse;
    }
    if (controls.tool != previousTool || controls.running) {
        controls.aiming = false;
    }
    if (IsKeyPressed(KEY_LEFT_BRACKET)) {
        controls.batch = std::max(1, controls.batch / 2);
    }
    if (IsKeyPressed(KEY_RIGHT_BRACKET)) {
        controls.batch = std::min(256, controls.batch * 2);
    }
    AppActions actions;
    actions.step = !controls.running && (IsKeyPressed(KEY_N) || press(Button::Step));
    actions.reset = IsKeyPressed(KEY_R) || press(Button::Reset);
    actions.clear = !controls.running && (IsKeyPressed(KEY_C) || press(Button::Clear));
    actions.fullscreen = IsKeyPressed(KEY_F11) || clicked(fullScreenBounds());
    actions.switchBackend = canSwitch && (IsKeyPressed(KEY_B) || press(Button::Backend));
    const bool canUseFiles = jsonAvailable() && !controls.running;
    actions.save = canUseFiles && (IsKeyPressed(KEY_F5) || press(Button::Save));
    actions.load = canUseFiles && (IsKeyPressed(KEY_F9) || press(Button::Load));
    actions.exportTrace = hasTrace && (IsKeyPressed(KEY_P) || press(Button::Export));
    actions.removePulse = !controls.running && scene.initial.type == InitialType::Gaussian && press(Button::RemovePulse);
    const auto* source = selectedSource(scene, controls);
    if (!controls.running && source && source->type == SourceType::Sine) {
        if (press(Button::Aim)) {
            controls.aiming = !controls.aiming;
        }
        actions.pointMode = source->directionDegrees && press(Button::Point);
        if (source->directionDegrees) {
            actions.turnSource = press(Button::RotateRight) - press(Button::RotateLeft);
        }
        if (actions.pointMode || actions.turnSource) {
            controls.aiming = false;
        }
    }
    return actions;
}

int editorCursor(const EditorLayout& layout, const Scene& scene, const AppControls& controls,
                 bool canSwitch, bool hasTrace, bool overEditableField)
{
    const auto mouse = GetMousePosition();
    const auto over = [&](Button button) {
        return CheckCollisionPointRec(mouse, buttonBounds(button, layout));
    };
    const auto* source = selectedSource(scene, controls);
    const bool overSourceControls = source && source->type == SourceType::Sine &&
        (over(Button::Aim) || (source->directionDegrees &&
          (over(Button::Point) || over(Button::RotateLeft) || over(Button::RotateRight))));
    const bool overButton = CheckCollisionPointRec(mouse, fullScreenBounds()) ||
                            over(Button::Run) || over(Button::Reset) ||
                            over(Button::Wall) || over(Button::Erase) ||
                            over(Button::Source) || over(Button::Probe) ||
                            (canSwitch && over(Button::Backend)) ||
                            (hasTrace && over(Button::Export)) ||
                            (!controls.running && (over(Button::Step) || over(Button::Clear) || over(Button::Pulse) ||
                             (scene.initial.type == InitialType::Gaussian && over(Button::RemovePulse)) ||
                             overSourceControls || (jsonAvailable() && (over(Button::Save) || over(Button::Load)))));
    return overButton ? MOUSE_CURSOR_POINTING_HAND
         : overEditableField ? MOUSE_CURSOR_CROSSHAIR : MOUSE_CURSOR_DEFAULT;
}

void drawHeader(const EditorFont& font, bool fullscreen)
{
    font.draw("VoxelWave", 20, 16, 31, ink);
    drawButton(font, fullScreenBounds(), fullscreen ? "Exit full screen" : "Full screen", "F11", 1);
}

void drawFieldLegend(const EditorFont& font, const EditorLayout& layout)
{
    const auto canvas = layout.canvas;
    const float x = canvas.x + 13;
    const float y = canvas.y + canvas.height - 35;
    DrawRectangleRec({x, y + 3, 12, 12}, {76, 91, 112, 255});
    font.draw("Wall", x + 19, y, 14, ink);
    DrawCircleV({x + 90, y + 9}, 6, GOLD);
    font.draw("Source", x + 102, y, 14, ink);
    DrawCircleLinesV({x + 189, y + 9}, 6, probeColor(0));
    font.draw("Probe", x + 201, y, 14, ink);
    int rampWidth = std::min(181, static_cast<int>(canvas.width - 265));
    if (rampWidth % 2 == 0) {
        --rampWidth;
    }
    if (rampWidth >= 72) {
        const int legendX = static_cast<int>(canvas.x + canvas.width) - 14 - rampWidth;
        const float labelY = y + 15;
        for (int i = 0; i < rampWidth; ++i) {
            const auto rgb = displayColor(2.0f * i / (rampWidth - 1) - 1.0f);
            DrawRectangle(legendX + i, static_cast<int>(y), 1, 10, {rgb[0], rgb[1], rgb[2], 255});
        }
        font.draw("-1", legendX, labelY, 12, muted);
        font.draw("0", legendX + (rampWidth - font.width("0", 12)) / 2, labelY, 12, muted);
        font.draw("+1", legendX + rampWidth - font.width("+1", 12), labelY, 12, muted);
    }
}

void drawFieldHover(const EditorFont& font, const EditorLayout& layout, const Scene& scene,
                    const FieldHover& hit, Vector2 mouse)
{
    const auto block = fieldBlockBounds(layout.field, scene, hit.block);
    const Color color = hit.probe ? probeColor(*hit.probe) : hit.source ? GOLD : Color{204, 224, 249, 255};
    const Vector2 center{block.x + block.width / 2, block.y + block.height / 2};
    if (hit.source || hit.probe) {
        DrawRing(center, 10, 13, 0, 360, 24, color);
    } else {
        const Rectangle bounds{block.x, block.y, block.width, block.height};
        DrawRectangleRec(bounds, Fade(color, 0.3f));
        DrawRectangleLinesEx(bounds, 2, color);
    }

    std::string title = "Reflecting wall";
    std::string detail = "Keeps the field at zero";
    if (hit.source) {
        const auto& source = scene.sources[*hit.source];
        title = source.directionDegrees ? "Directed source" : "Wave source";
        if (!source.enabled) {
            detail = "Disabled";
        } else if (source.type == SourceType::Sine) {
            detail = source.directionDegrees
                ? TextFormat("%g Hz sine wave, heading %.0f deg", source.frequencyHz,
                             std::fmod(std::fmod(*source.directionDegrees, 360.0) + 360.0, 360.0))
                : TextFormat("%g Hz sine wave", source.frequencyHz);
        } else {
            detail = "Gaussian pulse";
        }
    }
    if (hit.probe) {
        auto label = scene.probes[*hit.probe].label;
        std::replace(label.begin(), label.end(), '_', ' ');
        if (hit.source) {
            title = "Wave source and probe";
            detail = label.empty() ? detail : detail + " | " + label;
        } else {
            title = label.empty() ? "Probe" : "Probe: " + label;
            detail = "Records the wave at this point";
        }
    }

    constexpr float padding = 11;
    constexpr float height = 57;
    const auto canvas = layout.canvas;
    const float textWidth = std::max(font.width(title.c_str(), 16), font.width(detail.c_str(), 13));
    const float boxWidth = std::min({textWidth + 2 * padding + 3, 320.0f, canvas.width - 16});
    const float right = canvas.x + canvas.width - 8;
    const float bottom = canvas.y + canvas.height - 44;
    const float x = std::clamp(mouse.x + 18 + boxWidth <= right ? mouse.x + 18 : mouse.x - 18 - boxWidth,
                               canvas.x + 8, right - boxWidth);
    const float y = std::clamp(mouse.y + 18 + height <= bottom ? mouse.y + 18 : mouse.y - 18 - height,
                               canvas.y + 8, bottom - height);
    DrawRectangleRounded({x, y, boxWidth, height}, 0.18f, 8, {13, 22, 34, 255});
    DrawRectangleRoundedLinesEx({x, y, boxWidth, height}, 0.18f, 8, 1, color);
    BeginScissorMode(static_cast<int>(x + padding), static_cast<int>(y),
                     static_cast<int>(boxWidth - 2 * padding), static_cast<int>(height));
    font.draw(title.c_str(), x + padding, y + 9, 16, color);
    font.draw(detail.c_str(), x + padding, y + 31, 13, ink);
    EndScissorMode();
}

void drawControls(const EditorFont& font, const EditorLayout& layout, const AppControls& controls,
                  const char* backend, bool canSwitch, const Scene& scene, const ProbeHistory& history,
                  double probeRange, std::optional<std::size_t> hoveredProbe)
{
    const auto side = layout.sidebar;
    const float scale = layout.scale;
    const float x = side.x + 16 * scale;
    const float width = side.width - 32 * scale;
    const auto y = [&](float offset) { return side.y + offset * scale; };
    DrawRectangleRounded({side.x, side.y, side.width, side.height}, 0.05f, 10, panel);
    font.draw("Simulation", x, y(17), 24 * scale, ink);
    font.draw(controls.running ? "Running" : "Paused", x, y(50), 16 * scale,
              controls.running ? Color{141, 234, 169, 255} : muted);
    if (canSwitch) {
        drawButton(font, buttonBounds(Button::Backend, layout), backendLabel(backend), "B", scale);
    } else {
        const char* label = backendLabel(backend);
        font.draw(label, x + width - font.width(label, 16 * scale), y(22), 16 * scale, muted);
    }
    const auto button = [&](Button item, const char* label, const char* key,
                            bool selected = false, bool enabled = true, bool primary = false) {
        drawButton(font, buttonBounds(item, layout), label, key, scale, selected, enabled, primary);
    };
    button(Button::Run, controls.running ? "Pause" : "Run", "Space", false, true, true);
    button(Button::Step, "Step once", "N", false, !controls.running);
    button(Button::Reset, "Reset", "R");
    button(Button::Clear, "Clear scene", "C", false, !controls.running);

    font.draw("Edit the field", x, y(180), 20 * scale, ink);
    button(Button::Wall, "Paint walls", "1", controls.tool == Tool::Wall);
    button(Button::Erase, "Erase walls", "2", controls.tool == Tool::Erase);
    button(Button::Source, "Place source", "3", controls.tool == Tool::Source);
    button(Button::Probe, "Place probe", "4", controls.tool == Tool::Probe);
    button(Button::Pulse, "Starting pulse", "5", controls.tool == Tool::Pulse, !controls.running);
    button(Button::RemovePulse, "Remove pulse", "", false,
           !controls.running && scene.initial.type == InitialType::Gaussian);

    const char* instructions = "Click and drag to paint. Right-click erases.";
    switch (controls.tool) {
        case Tool::Erase: instructions = "Click and drag to remove walls."; break;
        case Tool::Source:
            instructions = controls.aiming ? "Click in the direction the source should face."
                                           : "Click to place or select a source.";
            break;
        case Tool::Probe: instructions = "Click to add a probe. Right-click removes it."; break;
        case Tool::Pulse: instructions = "Click open space to place or move the pulse."; break;
        case Tool::Wall: break;
    }
    font.draw(controls.running ? "Pause to edit the field." : instructions,
              x, y(348), std::max(12.0f, 14 * scale), muted);
    const auto* source = selectedSource(scene, controls);
    if (source && source->type == SourceType::Sine) {
        font.draw(TextFormat("%.0f Hz   Amplitude %.2f   Phase %.2f", source->frequencyHz, source->amplitude,
                             source->phaseRad), x, y(368), 14 * scale,
                  underResolved(*source, scene.config) ? accent : ink);
        font.draw(underResolved(*source, scene.config) ? "Short wavelength. Lower the frequency with Down."
                                                     : "Up/Down frequency   Left/Right amp   ,/. phase",
                  x, y(386), 12 * scale, muted);
        button(Button::Aim, controls.aiming ? "Cancel" : "Aim", "", controls.aiming, !controls.running);
        const bool directed = source->directionDegrees.has_value();
        button(Button::Point, "Point", "", !directed, !controls.running && directed);
        button(Button::RotateLeft, "-15 deg", "", false, !controls.running && directed);
        button(Button::RotateRight, "+15 deg", "", false, !controls.running && directed);
    } else if (source) {
        font.draw(TextFormat("Amplitude %.2f (Left/Right)   Peak %.1f ms", source->amplitude,
                             source->centerTime * 1000), x, y(368), 14 * scale, ink);
    } else {
        font.draw(TextFormat("Brush %d (wheel)   |   Batch limit %d ([ / ])", controls.brush, controls.batch),
                  x, y(372), std::max(12.0f, 14 * scale), ink);
        if (previewStepsPerFrame(scene, controls.batch) < controls.batch) {
            font.draw("Slow playback for continuous sources", x, y(397), 12 * scale, muted);
        }
    }
    DrawLineV({x, y(443)}, {x + width, y(443)}, line);
    drawTrace(font, layout, x, width, scene, history, probeRange, hoveredProbe);

    button(Button::Export, "Export CSV", "P", false, !history.frames().empty());
    if (jsonAvailable()) {
        button(Button::Save, "Save scene", "F5", false, !controls.running);
        button(Button::Load, "Load scene", "F9", false, !controls.running);
    }
}

}
