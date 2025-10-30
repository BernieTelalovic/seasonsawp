#include "pix/ColorAnalysis.hpp"
#include "pix/ColorSpace.hpp"
#include <cmath>

using namespace pix;

static bool in_band(float hdeg, const pix::HueBand& band) {
    float c = band.center_deg;
    float w = band.half_width_deg;
    auto norm = [](float h){ while(h<0) h+=360.0f; while(h>=360.0f) h-=360.0f; return h; };
    float d = std::fabs(norm(hdeg - c));
    d = std::min(d, 360.0f - d);
    if (w > 0.0f && d <= w) return true;
    if (band.extra_ranges_deg.size() % 2 == 0) {
        for (size_t i=0;i<band.extra_ranges_deg.size();i+=2) {
            float a = band.extra_ranges_deg[i];
            float b = band.extra_ranges_deg[i+1];
            float h = norm(hdeg);
            if (a <= b) { if (h >= a && h < b) return true; }
            else { if (h >= a || h < b) return true; }
        }
    }
    return false;
}

ColorStats ColorAnalyzer::analyze(const Image& img, const Config& cfg) const {
    using namespace pix::color;
    ColorStats st{};
    if (img.width <=0 || img.height <=0 || img.channels < 3) return st;

    double sumx=0.0, sumy=0.0, sums=0.0, sumv=0.0;
    std::size_t n = 0, green_cnt=0, red_cnt=0;

    for (int y=0; y<img.height; ++y) {
        auto row = img.row(y);
        for (int x=0; x<img.width; ++x) {
            std::uint8_t r = row[x*img.channels + 0];
            std::uint8_t g = row[x*img.channels + 1];
            std::uint8_t b = row[x*img.channels + 2];
            RGBf rgb = u8_to_rgb(r,g,b);
            HSVf hsv = rgb_to_hsv(rgb);
            float h = hsv.h, s = hsv.s, v = hsv.v;

            bool passes = (s >= std::min(cfg.green_band.sat_min, cfg.red_orange_band.sat_min)) &&
                          (v >= std::min(cfg.green_band.val_min, cfg.red_orange_band.val_min));
            if (passes) {
                if (in_band(h, cfg.green_band)) ++green_cnt;
                if (in_band(h, cfg.red_orange_band)) ++red_cnt;
            }

            float rad = h * float(M_PI/180.0);
            sumx += std::cos(rad);
            sumy += std::sin(rad);
            sums += s;
            sumv += v;
            ++n;
        }
    }
    if (n > 0) {
        st.mean_h = float(std::fmod(std::atan2(sumy, sumx) * 180.0 / M_PI + 360.0, 360.0));
        st.mean_s = float(sums / n);
        st.mean_v = float(sumv / n);
        st.frac_green = float(green_cnt) / float(n);
        st.frac_red   = float(red_cnt)   / float(n);
    }
    return st;
}

Dominant ColorAnalyzer::decide(const ColorStats& s, const Config& cfg) const {
    bool g = s.frac_green >= cfg.green_dominant_min_frac;
    bool r = s.frac_red   >= cfg.red_dominant_min_frac;
    if (g && !r) return Dominant::Green;
    if (r && !g) return Dominant::Red;
    return Dominant::Neither;
}
