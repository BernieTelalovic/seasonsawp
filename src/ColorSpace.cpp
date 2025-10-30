#include "pix/ColorSpace.hpp"
#include <algorithm>
#include <cmath>


namespace pix::color {

static inline float clamp01(float x){ return std::min(std::max(x, 0.0f), 1.0f); }

RGBf u8_to_rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    return { r/255.0f, g/255.0f, b/255.0f };
}

std::tuple<std::uint8_t,std::uint8_t,std::uint8_t> rgb_to_u8(RGBf rgb) {
    auto cr = static_cast<std::uint8_t>(std::round(clamp01(rgb.r) * 255.0f));
    auto cg = static_cast<std::uint8_t>(std::round(clamp01(rgb.g) * 255.0f));
    auto cb = static_cast<std::uint8_t>(std::round(clamp01(rgb.b) * 255.0f));
    return {cr,cg,cb};
}

HSVf rgb_to_hsv(RGBf in) {
    float r = in.r, g = in.g, b = in.b;
    float maxc = std::max({r,g,b});
    float minc = std::min({r,g,b});
    float v = maxc;
    float d = maxc - minc;
    float s = maxc == 0 ? 0 : d / maxc;
    float h = 0.0f;
    if (d != 0.0f) {
        if (maxc == r) h = (g - b) / d + (g < b ? 6.0f : 0.0f);
        else if (maxc == g) h = (b - r) / d + 2.0f;
        else h = (r - g) / d + 4.0f;
        h *= 60.0f;
    }
    return {h, s, v};
}

RGBf hsv_to_rgb(HSVf in) {
    float h = in.h, s = in.s, v = in.v;
    if (s <= 0.0f) return {v, v, v};
    h = std::fmod(h, 360.0f);
    if (h < 0) h += 360.0f;
    float c = v * s;
    float x = c * (1 - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    float r=0,g=0,b=0;
    int hi = static_cast<int>(h / 60.0f);
    switch (hi) {
        case 0: r=c; g=x; b=0; break;
        case 1: r=x; g=c; b=0; break;
        case 2: r=0; g=c; b=x; break;
        case 3: r=0; g=x; b=c; break;
        case 4: r=x; g=0; b=c; break;
        default: r=c; g=0; b=x; break;
    }
    return { r + m, g + m, b + m };
}

static inline float pivot_rgb(float u) {
    return (u <= 0.04045f) ? (u/12.92f) : std::pow((u + 0.055f)/1.055f, 2.4f);
}

LABf rgb_to_lab(RGBf rgb) {
    float r = pivot_rgb(rgb.r);
    float g = pivot_rgb(rgb.g);
    float b = pivot_rgb(rgb.b);

    float X = r*0.4124564f + g*0.3575761f + b*0.1804375f;
    float Y = r*0.2126729f + g*0.7151522f + b*0.0721750f;
    float Z = r*0.0193339f + g*0.1191920f + b*0.9503041f;

    float Xn = 0.95047f, Yn = 1.00000f, Zn = 1.08883f;
    auto f = [](float t){
        const float eps = 216.0f/24389.0f;
        const float kappa = 24389.0f/27.0f;
        return t > eps ? std::cbrt(t) : (kappa * t + 16.0f) / 116.0f;
    };

    float fx = f(X / Xn);
    float fy = f(Y / Yn);
    float fz = f(Z / Zn);

    LABf out;
    out.L = 116.0f * fy - 16.0f;
    out.a = 500.0f * (fx - fy);
    out.b = 200.0f * (fy - fz);
    return out;
}

float deltaE_euclidean(LABf a, LABf b) {
    float dL = a.L - b.L;
    float da = a.a - b.a;
    float db = a.b - b.b;
    return std::sqrt(dL*dL + da*da + db*db);
}
}

namespace {
    inline float sqr(float x)  { return x * x; }
    inline float pow7(float x) { float x2=x*x; float x4=x2*x2; return x4*x2*x; }
    inline float radf(float d) { return d * float(M_PI / 180.0); }
    inline float degf(float r) { return r * float(180.0 / M_PI); }

    // weighted core
    inline float dE00_core(pix::color::LABf A, pix::color::LABf B,
                           float kL, float kC, float kH)
    {
        // Implementation of CIEDE2000 color difference formula
        // Reference: https://hajim.rochester.edu/ece/sites/gsharma/papers/CIEDE2000CRNAFeb05.pdf
        // kL, kC, kH are unity for the generic metric
        const float C1 = std::sqrt(sqr(A.a) + sqr(A.b));
        const float C2 = std::sqrt(sqr(B.a) + sqr(B.b));
        const float Cbar = 0.5f * (C1 + C2);

        const float Cbar7 = pow7(Cbar);
        const float G = 0.5f * (1.0f - std::sqrt(Cbar7 / (Cbar7 + pow7(25.0f))));

        const float a1p = (1.0f + G) * A.a;
        const float a2p = (1.0f + G) * B.a;
        const float C1p = std::sqrt(sqr(a1p) + sqr(A.b));
        const float C2p = std::sqrt(sqr(a2p) + sqr(B.b));

        auto atan2deg = [](float y, float x) {
            float h = degf(std::atan2(y, x));
            return (h < 0.0f) ? (h + 360.0f) : h;
        };
        const float h1p = (C1p < 1e-8f) ? 0.0f : atan2deg(A.b, a1p);
        const float h2p = (C2p < 1e-8f) ? 0.0f : atan2deg(B.b, a2p);

        const float dLp = B.L - A.L;
        const float dCp = C2p - C1p;

        float dhp;
        if (C1p < 1e-8f || C2p < 1e-8f) {
            dhp = 0.0f;
        } else {
            float dh = h2p - h1p;
            if (dh > 180.0f) dh -= 360.0f;
            else if (dh < -180.0f) dh += 360.0f;
            dhp = 2.0f * std::sqrt(C1p * C2p) * std::sin(radf(dh * 0.5f));
        }

        const float Lbarp = 0.5f * (A.L + B.L);
        const float Cbarp = 0.5f * (C1p + C2p);

        float hbarp;
        if (C1p < 1e-8f || C2p < 1e-8f) {
            hbarp = h1p + h2p;
        } else {
            float hdiff = std::fabs(h1p - h2p);
            if (hdiff <= 180.0f) hbarp = 0.5f * (h1p + h2p);
            else                 hbarp = 0.5f * (h1p + h2p + ((h1p + h2p) < 360.0f ? 360.0f : -360.0f));
        }

        const float T =
              1.0f
            - 0.17f * std::cos(radf(hbarp - 30.0f))
            + 0.24f * std::cos(radf(2.0f * hbarp))
            + 0.32f * std::cos(radf(3.0f * hbarp + 6.0f))
            - 0.20f * std::cos(radf(4.0f * hbarp - 63.0f));

        const float Sl = 1.0f + (0.015f * sqr(Lbarp - 50.0f)) / std::sqrt(20.0f + sqr(Lbarp - 50.0f));
        const float Sc = 1.0f + 0.045f * Cbarp;
        const float Sh = 1.0f + 0.015f * Cbarp * T;

        const float Cbarp7 = pow7(Cbarp);
        const float Rc = 2.0f * std::sqrt(Cbarp7 / (Cbarp7 + pow7(25.0f)));
        const float dtheta = 30.0f * std::exp(-sqr((hbarp - 275.0f) / 25.0f));
        const float Rt = -std::sin(radf(2.0f * dtheta)) * Rc;

        const float dHp = dhp;
        const float Lterm = dLp / (kL * Sl);
        const float Cterm = dCp / (kC * Sc);
        const float Hterm = dHp / (kH * Sh);

        return std::sqrt(sqr(Lterm) + sqr(Cterm) + sqr(Hterm) + Rt * Cterm * Hterm);
    }
} // anonymous namespace

namespace pix::color {

float deltaE_ciede2000(LABf A, LABf B) {
    return dE00_core(A, B, 1.0f, 1.0f, 1.0f);
}

float deltaE_ciede2000_weighted(LABf A, LABf B, float kL, float kC, float kH) {
    return dE00_core(A, B, kL, kC, kH);
}

} // namespace pix::color
