#pragma once

#include <optional>
#include <string>

namespace voxelwave {

enum class SourceType { GaussianTime, Sine };

struct WaveSource {
    int x = 0;
    int y = 0;
    SourceType type = SourceType::Sine;
    double amplitude = 0.1;
    double frequencyHz = 500.0;
    double phaseRad = 0.0;
    double centerTime = 0.004;
    double sigmaTime = 0.001;
    bool enabled = true;
    std::optional<double> directionDegrees{}; // 0 points right, 90 points down.
};

double evaluateSource(const WaveSource& source, double time);

struct Probe {
    int x = 0;
    int y = 0;
    std::string label;
};

}
