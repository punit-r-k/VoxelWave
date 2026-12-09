#include "io/CsvWriter.hpp"

#include <iomanip>
#include <limits>
#include <locale>
#include <stdexcept>

namespace voxelwave {

ProbeFrame readProbes(const CompiledScene& scene, const std::vector<float>& field, std::uint64_t step)
{
    if (field.size() != scene.config.cellCount() || scene.probes.size() > maxSceneMarkers) {
        throw std::invalid_argument("Invalid field or probe count");
    }
    ProbeFrame frame{step, static_cast<double>(step) * scene.config.dt()};
    for (std::size_t i = 0; i < scene.probes.size(); ++i) {
        const auto& probe = scene.probes[i];
        if (probe.x < 0 || probe.x >= scene.config.width || probe.y < 0 || probe.y >= scene.config.height) {
            throw std::invalid_argument("Invalid probe coordinates");
        }
        frame.values[i] = field[static_cast<std::size_t>(probe.y) * scene.config.width + probe.x];
    }
    return frame;
}

void ProbeHistory::record(ProbeFrame frame)
{
    if (capacity_ == 0) {
        return;
    }
    frames_.push_back(frame);
    if (frames_.size() > capacity_) {
        frames_.pop_front();
    }
}

ProbeCsv::ProbeCsv(const std::string& path) : output_(path)
{
    if (!output_) {
        throw std::runtime_error("Could not open probe CSV: " + path);
    }
    output_.imbue(std::locale::classic());
    output_ << "step,time_s,probe_id,field\n" << std::setprecision(std::numeric_limits<double>::max_digits10);
}

void ProbeCsv::write(const ProbeFrame& frame, const std::vector<Probe>& probes)
{
    for (std::size_t i = 0; i < probes.size(); ++i) {
        output_ << frame.step << ',' << frame.time << ",\"";
        for (char character : probes[i].label) {
            if (character == '"') {
                output_ << '"';
            }
            output_ << character;
        }
        output_ << "\"," << frame.values.at(i) << '\n';
    }
}

void ProbeCsv::finish()
{
    output_.close();
    if (!output_) {
        throw std::runtime_error("Could not finish writing probe CSV");
    }
}

}
