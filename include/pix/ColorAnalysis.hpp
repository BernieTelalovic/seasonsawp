#pragma once
#include "pix/Image.hpp"
#include "pix/Config.hpp"

namespace pix {

struct ColorStats {
    float mean_h = 0.0f;
    float mean_s = 0.0f;
    float mean_v = 0.0f;
    float frac_green = 0.0f;
    float frac_red   = 0.0f;
};

enum class Dominant { Green, Red, Neither };

class ColorAnalyzer {
public:
    ColorStats analyze(const Image& img, const Config& cfg) const;
    Dominant   decide (const ColorStats& s, const Config& cfg) const;
};

} // namespace pix
