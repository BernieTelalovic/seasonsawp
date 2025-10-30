#include <catch2/catch_all.hpp>
#include "pix/Config.hpp"

TEST_CASE("load default config") {
    auto cfg = pix::load_config(std::filesystem::path(DEFAULT_CONFIG_PATH));
    REQUIRE(cfg.green_dominant_min_frac >= 0.0f);
    REQUIRE(cfg.red_dominant_min_frac   >= 0.0f);
}
