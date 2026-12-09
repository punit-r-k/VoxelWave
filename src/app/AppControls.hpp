#pragma once

#include "app/WorldEditor.hpp"
#include "io/CsvWriter.hpp"

#include <raylib.h>

namespace voxelwave {

enum class Tool { Wall, Erase, Source, Probe, Pulse };

struct AppControls {
    Tool tool = Tool::Wall;
    std::size_t source = 0;
    int brush = 1;
    int batch = 16;
    bool running = false;
    bool aiming = false;
};

struct AppActions {
    bool step = false;
    bool reset = false;
    bool clear = false;
    bool fullscreen = false;
    bool switchBackend = false;
    bool save = false;
    bool load = false;
    bool exportTrace = false;
    bool removePulse = false;
    bool pointMode = false;
    int turnSource = 0;
};

class EditorFont {
public:
    EditorFont();
    ~EditorFont();
    EditorFont(const EditorFont&) = delete;
    EditorFont& operator=(const EditorFont&) = delete;

    void draw(const char* label, float x, float y, float size, Color color) const;
    float width(const char* label, float size) const;

private:
    Font font_{};
};

AppActions readControls(AppControls& controls, const EditorLayout& layout, const Scene& scene,
                        bool canSwitch, bool hasTrace);
int editorCursor(const EditorLayout& layout, const Scene& scene, const AppControls& controls,
                 bool canSwitch, bool hasTrace, bool overEditableField);
void drawHeader(const EditorFont& font, bool fullscreen);
void drawFieldLegend(const EditorFont& font, const EditorLayout& layout);
void drawFieldHover(const EditorFont& font, const EditorLayout& layout, const Scene& scene,
                    const FieldHover& hit, Vector2 mouse);
void drawControls(const EditorFont& font, const EditorLayout& layout, const AppControls& controls,
                  const char* backend, bool canSwitch, const Scene& scene, const ProbeHistory& history,
                  double probeRange, std::optional<std::size_t> hoveredProbe);

}
