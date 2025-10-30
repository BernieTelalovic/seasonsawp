#include <catch2/catch_all.hpp>
#include "pix/ColorSpace.hpp"
using Catch::Approx;

TEST_CASE("rgb<->hsv round-trip basic gray") {
    pix::color::RGBf rgb{0.5f,0.5f,0.5f};
    auto hsv = pix::color::rgb_to_hsv(rgb);
    auto rgb2 = pix::color::hsv_to_rgb(hsv);
    REQUIRE(Approx(rgb2.r).margin(1e-3) == rgb.r);
    REQUIRE(Approx(rgb2.g).margin(1e-3) == rgb.g);
    REQUIRE(Approx(rgb2.b).margin(1e-3) == rgb.b);
}

TEST_CASE("DeltaE basics: identity and symmetry") {
    pix::color::LABf a{50.f, 2.5f, -3.1f};
    REQUIRE(pix::color::deltaE_euclidean(a,a) == Approx(0.0f));
    REQUIRE(pix::color::deltaE_ciede2000(a,a) == Approx(0.0f));

    pix::color::LABf b{52.f, 3.0f, -2.0f};
    auto d1 = pix::color::deltaE_ciede2000(a,b);
    auto d2 = pix::color::deltaE_ciede2000(b,a);
    REQUIRE(d1 == Approx(d2));
}

TEST_CASE("DeltaE ordering: bigger shift -> bigger ΔE00") {
    pix::color::LABf a{50.f, 0.f, 0.f};
    pix::color::LABf b{51.f, 1.f, 0.f};
    pix::color::LABf c{55.f, 5.f, 0.f};
    REQUIRE(pix::color::deltaE_ciede2000(a,b) < pix::color::deltaE_ciede2000(a,c));
}

using pix::color::RGBf;
TEST_CASE("rgb_to_lab gray has a≈b≈0") {
    for (float g : {0.0f, 0.18f, 0.5f, 0.8f, 1.0f}) {
        auto lab = pix::color::rgb_to_lab(RGBf{g,g,g});
        REQUIRE(std::fabs(lab.a) < 1e-3f);
        REQUIRE(std::fabs(lab.b) < 1e-3f);
    }
}

TEST_CASE("rgb_to_lab primary signs make sense") {
    auto red   = pix::color::rgb_to_lab({1,0,0});
    auto green = pix::color::rgb_to_lab({0,1,0});
    auto blue  = pix::color::rgb_to_lab({0,0,1});
    REQUIRE(red.a   > 0); REQUIRE(red.b   > 0);   // red ≈ +a, +b
    REQUIRE(green.a < 0); REQUIRE(green.b > 0);   // green ≈ -a, +b
    REQUIRE(blue.b  < 0);                         // blue ≈ b negative
}

TEST_CASE("DeltaE00 small across hue wrap") {
    using namespace pix::color;
    auto rgb1 = hsv_to_rgb({359.0f, 1.0f, 1.0f});
    auto rgb2 = hsv_to_rgb({  1.0f, 1.0f, 1.0f});
    auto d = deltaE_ciede2000(rgb_to_lab(rgb1), rgb_to_lab(rgb2));

    auto rgb_far = hsv_to_rgb({180.0f, 1.0f, 1.0f});
    auto d_far = deltaE_ciede2000(rgb_to_lab(rgb1), rgb_to_lab(rgb_far));

    REQUIRE(d < d_far);          // near wrap should be closer than opposite hue
    REQUIRE(d < 5.0f);           // sanity bound (tunable)
}

TEST_CASE("Weighted DeltaE00") {
    using namespace pix::color;
    auto A = LABf{50.f, 10.f, 10.f};
    auto B = LABf{55.f, 10.f, 10.f}; // only L differs
    auto d1 = deltaE_ciede2000_weighted(A,B, 1.0f,1.0f,1.0f);
    auto d2 = deltaE_ciede2000_weighted(A,B, 2.0f,1.0f,1.0f);
    REQUIRE(d2 < d1); // larger kL down-weights lightness differences
}
