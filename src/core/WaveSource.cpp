#include "core/WaveSource.hpp"

#include <cmath>

namespace voxelwave {

double evaluateSource(const WaveSource& source, double time)
{
    if (source.type == SourceType::GaussianTime) {
        const double offset = (time - source.centerTime) / source.sigmaTime;
        return source.amplitude * std::exp(-0.5 * offset * offset);
    }
    constexpr double tau = 6.28318530717958647692;
    const double cycles = std::fmod(source.frequencyHz * time, 1.0);
    return source.amplitude * std::sin(tau * cycles + std::fmod(source.phaseRad, tau));
}

}
