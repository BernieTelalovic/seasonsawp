#pragma once
#include <iostream>
#include <string>
#include <filesystem>
#include "pix/Config.hpp"
#include "pix/IO.hpp"
#include "pix/ColorAnalysis.hpp"
#include "pix/ColorMapping.hpp"
#include "pix/metrics/Metric.hpp"

namespace app {

inline int run_with_metric(const char* metric_name, int argc, char** argv) {
    try {
        if (argc < 2) {
            std::cerr << "Usage: " << argv[0]
                      << " <input-image> [--out out.png] [--config path]\n";
            return 2;
        }
        std::filesystem::path in = argv[1];
        std::filesystem::path out;
        std::filesystem::path cfgroot = std::filesystem::path(DEFAULT_CONFIG_PATH);

        for (int i=2; i<argc; ++i) {
            std::string a = argv[i];
            if (a == "--out" && i+1 < argc)    out = argv[++i];
            else if (a == "--config" && i+1 < argc) cfgroot = argv[++i];
        }

        auto cfg = pix::load_config(cfgroot);

        // build the metric with cfg weights
        auto metric = pix::metrics::make_metric(metric_name ? metric_name : "euclidean", cfg);

        auto img  = pix::Image::from_file(in);
        pix::ColorAnalyzer analyzer;
        auto stats = analyzer.analyze(img, cfg);
        auto dom   = analyzer.decide(stats, cfg);

        pix::ColorMapper mapper;
        auto mapping = mapper.build(img, dom, cfg, metric);
        mapper.apply(img, mapping);

        if (out.empty()) out = img.with_suffix("_seasonswap");
        pix::io::save(img, out);
        std::cout << "Wrote: " << out << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

} // namespace app

