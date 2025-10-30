#include <catch2/catch_all.hpp>
#include <numeric>
#include "pix/ColorMapping.hpp"
#include "pix/ColorAnalysis.hpp"
#include "pix/Config.hpp"
#include "pix/ColorSpace.hpp"

using pix::Image;
using pix::Dominant;

static Image make_rgba_image(int w, int h, const std::vector<std::array<uint8_t,4>>& px)
{
    REQUIRE(int(px.size()) == w*h);
    Image img;
    img.width = w; img.height = h; img.channels = 4; img.stride = w * 4;
    img.rgba.resize(size_t(img.height) * size_t(img.stride));
    for (int y=0; y<h; ++y) {
        auto* row = img.rgba.data() + size_t(y) * size_t(img.stride);
        for (int x=0; x<w; ++x) {
            const auto& p = px[size_t(y)*size_t(w) + size_t(x)];
            row[x*4+0] = p[0]; row[x*4+1] = p[1]; row[x*4+2] = p[2]; row[x*4+3] = p[3];
        }
    }
    return img;
}


TEST_CASE("Tolerance controls selection size") {
    auto cfg = pix::load_config(std::filesystem::path(DEFAULT_CONFIG_PATH));

    // 1x5 row of greenish pixels with varying closeness
    auto img = make_rgba_image(5, 1, {
        std::array<uint8_t,4>{  40,180, 40,255},
        std::array<uint8_t,4>{  60,170, 60,255},
        std::array<uint8_t,4>{  80,150, 80,255},
        std::array<uint8_t,4>{ 100,130,100,255},
        std::array<uint8_t,4>{ 120,120,120,255}, // slightly grayish, may get gated
    });

    pix::ColorAnalyzer az;
    auto dom = az.decide(az.analyze(img, cfg), cfg);
    REQUIRE(dom == Dominant::Green);

    auto metric = [](const pix::color::LABf& a, const pix::color::LABf& b){
        return pix::color::deltaE_ciede2000(a,b);
    };

    pix::ColorMapper mapper;

    auto cfg_lo = cfg; cfg_lo.mapping.deltaE_tol = 8.0f;
    auto map_lo = mapper.build(img, dom, cfg_lo, metric);
    unsigned sel_lo = std::accumulate(map_lo.mask.begin(), map_lo.mask.end(), 0u);

    auto cfg_hi = cfg; cfg_hi.mapping.deltaE_tol = 30.0f;
    auto map_hi = mapper.build(img, dom, cfg_hi, metric);
    unsigned sel_hi = std::accumulate(map_hi.mask.begin(), map_hi.mask.end(), 0u);

    REQUIRE(sel_hi >= sel_lo);
    REQUIRE(sel_hi > 0u); // should select at least one
}

TEST_CASE("Hue strength 0 keeps image identical while mask may still select") {
    auto cfg = pix::load_config(std::filesystem::path(DEFAULT_CONFIG_PATH));

    auto img = make_rgba_image(2, 2, {
        std::array<uint8_t,4>{  40,180, 40,255}, std::array<uint8_t,4>{  60,170, 60,255},
        std::array<uint8_t,4>{  80,150, 80,255}, std::array<uint8_t,4>{ 100,130,100,255},
    });

    pix::ColorAnalyzer az;
    auto dom = az.decide(az.analyze(img, cfg), cfg);
    REQUIRE(dom == Dominant::Green);

    cfg.mapping.deltaE_tol = 40.0f;   // ensure some selection
    cfg.mapping.hue_strength = 0.0f;  // NO hue rotation

    auto metric = [](const pix::color::LABf& a, const pix::color::LABf& b){
        return pix::color::deltaE_ciede2000(a,b);
    };

    pix::ColorMapper mapper;
    auto mapping = mapper.build(img, dom, cfg, metric);

    // Apply and compare buffers
    auto out = img;
    mapper.apply(out, mapping);

    REQUIRE(out.rgba == img.rgba); // no pixel changed
    // But mask should have selected at least one pixel
    unsigned sel = std::accumulate(mapping.mask.begin(), mapping.mask.end(), 0u);
    REQUIRE(sel > 0u);
}