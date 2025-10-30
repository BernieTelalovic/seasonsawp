#pragma once
#include <functional>
#include <string_view>
#include "pix/ColorSpace.hpp"
#include "pix/Config.hpp"

namespace pix::metrics {

// Callable so we can capture kL/kC/kH from Config
using MetricFn = std::function<float(const pix::color::LABf&, const pix::color::LABf&)>;

// Build a metric by name ("euclidean", "ciede2000") with cfg weights
MetricFn make_metric(std::string_view name, const pix::Config& cfg);

} // namespace pix::metrics