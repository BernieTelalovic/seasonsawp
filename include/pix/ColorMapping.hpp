#pragma once
#include <vector>
#include "pix/Image.hpp"
#include "pix/Config.hpp"
#include "pix/ColorSpace.hpp"
#include "pix/ColorAnalysis.hpp"
#include "pix/metrics/Metric.hpp"

namespace pix {

struct Mapping {
    std::vector<std::uint8_t> mask;     // 1 = modify, 0 = keep
    std::vector<std::uint8_t> rgba_out; // same size as img.rgba
};

class ColorMapper {
public:
    Mapping build(const Image& img,
                  Dominant dom,
                  const Config& cfg,
                  metrics::MetricFn metric) const;

    void apply(Image& img, const Mapping& m) const;
};

} // namespace pix
