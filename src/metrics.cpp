#include "pix/metrics/Metric.hpp"

namespace pix::metrics {

MetricFn make_metric(std::string_view name, const pix::Config& cfg) {
    using namespace pix::color;

    if (name == "euclidean" || name == "l2" || name == "lab") {
        return [](const LABf& a, const LABf& b) { return deltaE_euclidean(a, b); };
    }

    // default: CIEDE2000, capturing weights from cfg
    const float kL = cfg.ciede2000.kL;
    const float kC = cfg.ciede2000.kC;
    const float kH = cfg.ciede2000.kH;
    return [=](const LABf& a, const LABf& b) {
        return deltaE_ciede2000_weighted(a, b, kL, kC, kH);
    };
}

// (Optional: keep these if other code still references them; harmless.)
float euclidean_lab(const pix::color::LABf& a, const pix::color::LABf& b) noexcept {
    return pix::color::deltaE_euclidean(a,b);
}
float ciede2000(const pix::color::LABf& a, const pix::color::LABf& b) noexcept {
    return pix::color::deltaE_ciede2000(a,b);
}

} // namespace pix::metrics
