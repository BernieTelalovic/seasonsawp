#include "pix/ColorMapping.hpp"
#include <algorithm>
#include <cmath>

using namespace pix;

namespace {

    static inline float norm_h(float h){ while(h<0) h+=360.0f; while(h>=360.0f) h-=360.0f; return h; }

    static bool in_band(float hdeg, const pix::HueBand& band) {
        float c = band.center_deg;
        float w = band.half_width_deg;
        float h = norm_h(hdeg);
        auto circdist = [&](float a, float b){
            float d = std::fabs(a-b);
            return std::min(d, 360.0f - d);
        };
        if (w > 0.0f && circdist(h, c) <= w) return true;
        if (band.extra_ranges_deg.size() % 2 == 0) {
            for (size_t i=0;i<band.extra_ranges_deg.size();i+=2) {
                float a = norm_h(band.extra_ranges_deg[i]);
                float b = norm_h(band.extra_ranges_deg[i+1]);
                if (a <= b) { if (h >= a && h < b) return true; }
                else        { if (h >= a || h < b) return true; }
            }
        }
        return false;
    }

    // Shortest signed hue delta (deg), in [-180,180]
    static float shortest_hue_delta(float from_deg, float to_deg) {
        float a = norm_h(from_deg), b = norm_h(to_deg);
        float d = b - a;
        if (d > 180.0f) d -= 360.0f;
        if (d < -180.0f) d += 360.0f;
        return d;
    }

    // Build a LAB “anchor” from a band’s center hue at full sat/value (HSV → RGB → LAB)
    static pix::color::LABf anchor_from_band(const pix::HueBand& band) {
        using namespace pix::color;
        HSVf hsv{ band.center_deg, 1.0f, 1.0f };
        RGBf rgb = hsv_to_rgb(hsv);
        return rgb_to_lab(rgb);
    }

    // Helper: convert u8 RGB triplet (no alpha) to LAB
    static inline pix::color::LABf u8rgb_to_lab(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
        using namespace pix::color;
        return rgb_to_lab(RGBf{ r/255.0f, g/255.0f, b/255.0f });
    }
}

// Main build: generate mask and output buffer
Mapping ColorMapper::build(const Image& img,
                           Dominant dom,
                           const Config& cfg,
                           metrics::MetricFn metric) const
{
    Mapping m;
    const std::size_t N = std::size_t(img.width) * std::size_t(img.height);
    m.mask.assign(N, 0);
    m.rgba_out = img.rgba; // start as copy

    if (img.width <= 0 || img.height <= 0 || img.channels < 3) return m;

    // Decide source band (what we will modify) and target band (where we push hue to)
    const HueBand* srcBand = nullptr;
    const HueBand* dstBand = nullptr;

    switch (dom) {
        case Dominant::Green:
            srcBand = &cfg.green_band;
            dstBand = &cfg.red_orange_band;
            break;
        case Dominant::Red:
            srcBand = &cfg.red_orange_band;
            dstBand = &cfg.green_band;
            break;
        default:
            // No strong dominance -> nothing to do
            return m;
    }

    // Anchors for masking: "canonical" source hue and destination hue
    const color::LABf srcAnchorLab = anchor_from_band(*srcBand);
    const color::LABf dstAnchorLab = anchor_from_band(*dstBand);

    // Hue shift amount (deg) we’ll apply in HSV to pixels that pass the mask
    const float hueDelta = shortest_hue_delta(srcBand->center_deg, dstBand->center_deg);

    // Tolerances (could move to config.toml later)
    const float tolDeltaE   = cfg.mapping.deltaE_tol; // ΔE00 threshold for “close enough to source hue”
    const float hueStrength = cfg.mapping.hue_strength;
    const float satMin = std::min(srcBand->sat_min, std::max(cfg.protected_blue_band.sat_min, 0.0f)); // keep source’s sat gate
    const float valMin = std::min(srcBand->val_min, std::max(cfg.protected_blue_band.val_min, 0.0f));

    // Iterate pixels
    for (int y = 0; y < img.height; ++y) {
        const std::uint8_t* rowIn  = img.rgba.data() + std::size_t(y) * std::size_t(img.stride);
        std::uint8_t*       rowOut = m.rgba_out.data() + std::size_t(y) * std::size_t(img.stride);

        for (int x = 0; x < img.width; ++x) {
            const int i = x * img.channels;
            const std::uint8_t r = rowIn[i+0];
            const std::uint8_t g = rowIn[i+1];
            const std::uint8_t b = rowIn[i+2];
            // alpha passthrough if present
            const std::uint8_t a = (img.channels >= 4) ? rowIn[i+3] : 255;

            // Quick HSV gating: low-sat/low-val → likely gray; also skip protected blue band.
            pix::color::HSVf hsv = pix::color::rgb_to_hsv(pix::color::RGBf{ r/255.f, g/255.f, b/255.f });
            const bool sat_ok = (hsv.s >= srcBand->sat_min && hsv.v >= srcBand->val_min);
            const bool in_src = in_band(hsv.h, *srcBand);
            const bool in_protected_blue = in_band(hsv.h, cfg.protected_blue_band);
            const bool looks_gray = (hsv.s < cfg.protected_gray_band.sat_min);

            bool pass = false;
            float t = 0.0f;

            if (sat_ok && in_src && !(cfg.mapping.protect_blue && in_protected_blue)
                    && !(cfg.mapping.protect_gray && looks_gray)) {

                const auto lab = u8rgb_to_lab(r,g,b);
                const float dE = metric(lab, srcAnchorLab);

                // Linear soft mask: 1 at dE=0, 0 at dE>=tol
                if (tolDeltaE > 0.0f) {
                    t = 1.0f - (dE / tolDeltaE);
                    if (t < 0.0f) t = 0.0f;
                    if (t > 1.0f) t = 1.0f;
                } else {
                    t = 0.0f; // degenerate tol ⇒ no change
                }
                pass = (t > 0.0f);
            }

            const std::size_t idx = std::size_t(y) * std::size_t(img.width) + std::size_t(x);
            if (pass) {
                m.mask[idx] = 1;

                // Rotate hue by a fraction of the full delta
                pix::color::HSVf newHsv = hsv;
                newHsv.h = norm_h(hsv.h + (hueDelta * hueStrength ));

                pix::color::RGBf newRgb = pix::color::hsv_to_rgb(newHsv);
                auto [nr, ng, nb] = pix::color::rgb_to_u8(newRgb);
                rowOut[i+0] = nr; rowOut[i+1] = ng; rowOut[i+2] = nb;
                if (img.channels >= 4) rowOut[i+3] = a;
            } else {
                // passthrough
                rowOut[i+0] = r; rowOut[i+1] = g; rowOut[i+2] = b;
                if (img.channels >= 4) rowOut[i+3] = a;
            }
        }
    }
    return m;
}

void ColorMapper::apply(Image& img, const Mapping& m) const {
    // Write back only masked pixels (so we keep untouched pixels bit-exact)
    if (m.rgba_out.size() != img.rgba.size() || m.mask.size() != std::size_t(img.width)*std::size_t(img.height))
        return;

    for (int y = 0; y < img.height; ++y) {
        std::uint8_t*       rowDst = img.rgba.data()     + std::size_t(y) * std::size_t(img.stride);
        const std::uint8_t* rowSrc = m.rgba_out.data()   + std::size_t(y) * std::size_t(img.stride);
        for (int x = 0; x < img.width; ++x) {
            const std::size_t idx = std::size_t(y) * std::size_t(img.width) + std::size_t(x);
            const int i = x * img.channels;
            if (m.mask[idx]) {
                rowDst[i+0] = rowSrc[i+0];
                rowDst[i+1] = rowSrc[i+1];
                rowDst[i+2] = rowSrc[i+2];
                if (img.channels >= 4) rowDst[i+3] = rowSrc[i+3];
            }
        }
    }
}

