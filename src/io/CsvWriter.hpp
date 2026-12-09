#pragma once

#include "core/Scene.hpp"

#include <array>
#include <deque>
#include <fstream>

namespace voxelwave {

struct ProbeFrame {
    std::uint64_t step;
    double time;
    std::array<float, maxSceneMarkers> values{};
};

ProbeFrame readProbes(const CompiledScene& scene, const std::vector<float>& field, std::uint64_t step);

class ProbeHistory {
public:
    explicit ProbeHistory(std::size_t capacity) : capacity_(capacity) {}
    void record(ProbeFrame frame);
    void clear() { frames_.clear(); }
    const std::deque<ProbeFrame>& frames() const noexcept { return frames_; }

private:
    std::size_t capacity_;
    std::deque<ProbeFrame> frames_;
};

class ProbeCsv {
public:
    explicit ProbeCsv(const std::string& path);
    void write(const ProbeFrame& frame, const std::vector<Probe>& probes);
    void finish();

private:
    std::ofstream output_;
};

}
