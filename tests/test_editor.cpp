#include "TestSupport.hpp"
#include "app/WorldEditor.hpp"

#include <cmath>
#include <limits>

using voxelwave::test::require;

int main()
{
    return voxelwave::test::run([] {
        const auto layout = voxelwave::editorLayout(1440, 900, 64, 64);
        const auto viewport = layout.field;
        const auto first = voxelwave::blockAt(viewport, viewport.x, viewport.y, 64, 64);
        const auto last = voxelwave::blockAt(viewport, viewport.x + viewport.width - 1,
                                             viewport.y + viewport.height - 1, 64, 64);
        require(first && first->x == 0 && first->y == 0, "Top-left viewport corner");
        require(last && last->x == 63 && last->y == 63, "Bottom-right interior pixel");
        require(!voxelwave::blockAt(viewport, viewport.x + viewport.width, viewport.y, 64, 64),
                "Right boundary belongs outside the viewport");
        require(!voxelwave::blockAt(viewport, layout.sidebar.x + 16, layout.sidebar.y + 16, 64, 64), "Toolbar cannot paint");
        const auto resized = voxelwave::editorLayout(840, 620, 40, 20).field;
        require(resized.width == 2 * resized.height, "Resizing preserves rectangular aspect ratio");
        require(!voxelwave::blockAt(resized, resized.x + 3, resized.y - 1, 40, 20), "Letterbox cannot paint");

        const auto fullscreen = voxelwave::editorLayout(1920, 1080, 64, 64);
        require(fullscreen.field.width > viewport.width && fullscreen.field.height > viewport.height,
                "Fullscreen increases the field size");
        require(fullscreen.field.x + fullscreen.field.width < fullscreen.sidebar.x &&
                fullscreen.field.y + fullscreen.field.height < fullscreen.footerY,
                "Fullscreen keeps tools and status outside the field");

        voxelwave::Scene inspect(10, 6, 1);
        inspect.blocks.at(1, 1) = 1;
        inspect.sources.push_back({4, 2});
        inspect.probes.push_back({4, 2, "shared_probe"});
        inspect.probes.push_back({5, 2, "other_probe"});
        const voxelwave::Viewport smallField{10, 20, 80, 48};
        const auto wall = voxelwave::fieldObjectAt(smallField, inspect, 22, 32);
        require(wall && wall->block.x == 1 && wall->block.y == 1 && !wall->source && !wall->probe,
                "Hover identifies a wall by block coordinates");
        const auto shared = voxelwave::fieldObjectAt(smallField, inspect, 46, 40);
        require(shared && shared->source == 0 && shared->probe == 0,
                "Hover recognizes a source and probe sharing a block");
        const auto nearProbe = voxelwave::fieldObjectAt(smallField, inspect, 51, 40);
        require(nearProbe && !nearProbe->source && nearProbe->probe == 1,
                "The nearest visible marker wins when hit areas overlap");
        const auto markerEdge = voxelwave::fieldObjectAt(smallField, inspect, 60, 40);
        require(markerEdge && markerEdge->probe == 1,
                "Marker remains hoverable across its block edge");
        require(!voxelwave::fieldObjectAt(smallField, inspect, 70, 62) &&
                !voxelwave::fieldObjectAt(smallField, inspect, 9, 40),
                "Empty space and mouse positions outside the field have no object");

        voxelwave::Scene pulseScene(5, 5, 2);
        pulseScene.blocks.at(2, 1) = 1;
        require(!voxelwave::placeInitialPulse(pulseScene, {0, 3}) &&
                !voxelwave::placeInitialPulse(pulseScene, {4, 3}) &&
                pulseScene.initial.type == voxelwave::InitialType::Zero, "Pulse cannot be placed on an edge or wall");
        require(voxelwave::placeInitialPulse(pulseScene, {3, 3}) &&
                pulseScene.initial.type == voxelwave::InitialType::Gaussian && pulseScene.initial.centerX == 3 &&
                pulseScene.initial.centerY == 3, "Placement stores simulation sample coordinates");
        require(voxelwave::placeInitialPulse(pulseScene, {7, 6}) && pulseScene.initial.centerX == 7 &&
                pulseScene.initial.centerY == 6 && !voxelwave::placeInitialPulse(pulseScene, {7, 6}),
                "The pulse can be moved without creating a second pulse");

        const auto zero = voxelwave::displayColor(0);
        const auto positive = voxelwave::displayColor(1);
        const auto negative = voxelwave::displayColor(-1);
        require(zero == std::array<std::uint8_t, 3>{22, 28, 38} &&
                positive == std::array<std::uint8_t, 3>{255, 183, 81} &&
                negative == std::array<std::uint8_t, 3>{48, 144, 255}, "Signed display palette");
        require(voxelwave::displayColor(0.5f) == std::array<std::uint8_t, 3>{139, 106, 60} &&
                voxelwave::displayColor(-0.5f) == std::array<std::uint8_t, 3>{35, 86, 147},
                "Intermediate values interpolate on each side of neutral");
        require(positive == voxelwave::displayColor(9) && negative == voxelwave::displayColor(-9), "Fixed-scale saturation");
        require(voxelwave::displayColor(std::numeric_limits<float>::infinity()) == std::array<std::uint8_t, 3>{255, 0, 255}, "Nonfinite warning color");

        voxelwave::Scene scene(5, 5, 1);
        require(voxelwave::previewStepsPerFrame(scene, 16) == 16, "Free pulse keeps the selected batch");
        scene.sources.push_back({2, 2, voxelwave::SourceType::Sine, 0.25, 500.0});
        auto stepsPerFrame = voxelwave::previewStepsPerFrame(scene, 16);
        require(stepsPerFrame > 2 && stepsPerFrame < 3 &&
                voxelwave::previewStepsPerFrame(scene, 1) == 1,
                "A driven preview caps the visible rate and respects smaller user batches");
        double remainder = 0.0;
        int totalSteps = 0;
        for (int frame = 0; frame < voxelwave::editorTargetFps; ++frame) {
            const int steps = voxelwave::takePreviewSteps(stepsPerFrame, remainder);
            require(steps == 2 || steps == 3, "Driven preview advances in small batches");
            totalSteps += steps;
        }
        require(std::abs(totalSteps * scene.config.dt() * 500.0 - 2.0) < 0.02,
                "One second at target FPS shows about two source cycles");
        scene.sources.push_back({3, 2, voxelwave::SourceType::Sine, 0.25, 12000.0});
        stepsPerFrame = voxelwave::previewStepsPerFrame(scene, 16);
        remainder = 0.0;
        totalSteps = 0;
        for (int frame = 0; frame < voxelwave::editorTargetFps; ++frame) {
            const int steps = voxelwave::takePreviewSteps(stepsPerFrame, remainder);
            require(steps == 0 || steps == 1, "Fast sources can wait between individual steps");
            totalSteps += steps;
        }
        require(totalSteps > 0 && totalSteps * scene.config.dt() * 12000.0 <= 2.0,
                "Fast preview advances without exceeding the phase budget");
        scene.sources[0].enabled = false;
        scene.sources[1].amplitude = 0;
        require(voxelwave::previewStepsPerFrame(scene, 16) == 16, "Silent sources leave the cadence alone");

        const double probeRange = voxelwave::expandProbeRange(voxelwave::initialProbeRange, -0.07f);
        require(probeRange >= 0.07f && probeRange <= 0.14f &&
                voxelwave::expandProbeRange(probeRange, 0.002f) == probeRange &&
                voxelwave::expandProbeRange(probeRange, std::numeric_limits<float>::infinity()) == probeRange,
                "The probe scale expands without shrinking or reacting to invalid samples");
        scene.sources.clear();
        require(voxelwave::paintBlocks(scene, {0, 0}, 4, true), "Brush can touch an edge");
        require(scene.blocks.at(0, 0) == 1 && scene.blocks.at(2, 2) == 1 && scene.blocks.at(3, 3) == 0,
                "Brush clips to scene");
        require(voxelwave::paintBlocks(scene, {0, 0}, 4, false) && scene.blocks.at(0, 0) == 0,
                "Erase restores free space");
    });
}
