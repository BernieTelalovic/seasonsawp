#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <optional>

namespace pix {

struct HueBand {
    float center_deg = 0.0f;
    float half_width_deg = 0.0f;
    float sat_min = 0.0f;
    float val_min = 0.0f;
    std::vector<float> extra_ranges_deg;
};

struct MetricEuclidean { std::string space = "Lab"; float wL=1.f, wC=1.f, wH=1.f; };
struct MetricCIEDE2000 { float kL=1.f, kC=1.f, kH=1.f; };

struct GoldenTolerance {
    double deltaE_mean_max = 0.5;
    double deltaE_max_max  = 2.0;
    bool   require_exact_indices = false;
};

// NEW: mapping tolerances & behavior
struct MappingParams {
    float deltaE_tol = 18.0f;   // ΔE00 threshold for “is in source band”
    float hue_strength = 1.0f;  // 0..1 fraction of hue shift to apply
    float partial_lerp = 1.0f;  // 0..1, 1 = full hue rotation, 0.5 = half way
    bool  protect_blue = true;  // honor protected_blue_band
    bool  protect_gray = true;  // honor protected_gray_band (low-sat)
};

struct Config {
    HueBand green_band;
    HueBand red_orange_band;
    HueBand protected_blue_band;
    HueBand protected_gray_band;

    float green_dominant_min_frac = 0.40f;
    float red_dominant_min_frac   = 0.40f;

    MetricEuclidean euclidean;
    MetricCIEDE2000 ciede2000;

    GoldenTolerance golden;

    // NEW:
    MappingParams mapping;

    std::filesystem::path config_root;
};

Config load_config(const std::filesystem::path& root_or_file,
                   std::optional<std::string> metric_override = std::nullopt);

} // namespace pix
