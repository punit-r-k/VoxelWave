#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace voxelwave {

struct ErrorMetrics {
    double relativeL2;
    double maxAbs;
};

template <typename Actual, typename Reference>
ErrorMetrics measureError(const std::vector<Actual>& actual,
                          const std::vector<Reference>& reference)
{
    if (actual.size() != reference.size() || actual.empty()) {
        throw std::invalid_argument("Error measurement requires equal nonempty fields");
    }
    double differenceNorm = 0.0;
    double referenceNorm = 0.0;
    double maxAbs = 0.0;
    for (std::size_t i = 0; i < actual.size(); ++i) {
        const double expected = reference[i];
        const double difference = static_cast<double>(actual[i]) - expected;
        if (!std::isfinite(expected) || !std::isfinite(difference)) {
            throw std::domain_error("Nonfinite field in error measurement");
        }
        differenceNorm += difference * difference;
        referenceNorm += expected * expected;
        maxAbs = std::max(maxAbs, std::abs(difference));
    }
    if (!std::isfinite(differenceNorm) || !std::isfinite(referenceNorm)) {
        throw std::overflow_error("Field norm exceeds double precision range");
    }
    referenceNorm = std::sqrt(referenceNorm);
    return {referenceNorm <= 1e-12 ? maxAbs : std::sqrt(differenceNorm) / referenceNorm, maxAbs};
}

}
