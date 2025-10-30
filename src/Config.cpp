#include "pix/Config.hpp"
#include <stdexcept>
#include <string>
#include <toml++/toml.h>

using namespace pix;

static void load_hue_band(const toml::table* t, HueBand& b) {
    if (!t) return;
    if (auto v = t->get("center_deg"))      b.center_deg = float(v->value_or(0.0));
    if (auto v = t->get("half_width_deg"))  b.half_width_deg = float(v->value_or(0.0));
    if (auto v = t->get("sat_min"))         b.sat_min = float(v->value_or(0.0));
    if (auto v = t->get("val_min"))         b.val_min = float(v->value_or(0.0));
    if (auto arr = t->get("range_deg")) {
        if (auto *a = arr->as_array()) {
            b.extra_ranges_deg.clear();
            for (auto &elem : *a) {
                if (auto *fp = elem.as_floating_point()) b.extra_ranges_deg.push_back(float(fp->get()));
                else if (auto *iv = elem.as_integer())   b.extra_ranges_deg.push_back(float(iv->get()));
            }
        }
    }
}

static toml::table load_table(const std::filesystem::path& p) {
    try { return toml::parse_file(p.string()); }
    catch (const toml::parse_error& e) {
        throw std::runtime_error(std::string("Config parse error in ") + p.string() + ": " + e.what());
    }
}

Config pix::load_config(const std::filesystem::path& root_or_file,
                        std::optional<std::string> metric_override) {
    Config cfg;

    std::filesystem::path root = root_or_file;
    toml::table base;

    if (std::filesystem::is_regular_file(root)) {
        base = load_table(root);
        root = root.parent_path();
    } else {
        auto def = root / "defaults.toml";
        if (std::filesystem::exists(def)) {
            base = load_table(def);
        } else {
            std::filesystem::path d = std::filesystem::path(DEFAULT_CONFIG_PATH) / "defaults.toml";
            if (std::filesystem::exists(d)) { base = load_table(d); root = std::filesystem::path(DEFAULT_CONFIG_PATH); }
            else throw std::runtime_error("No config found: " + def.string());
        }
    }
    cfg.config_root = root;

    if (auto *bands = base["bands"].as_table()) {
        load_hue_band(bands->get_as<toml::table>("green"), cfg.green_band);
        load_hue_band(bands->get_as<toml::table>("red_orange"), cfg.red_orange_band);
        load_hue_band(bands->get_as<toml::table>("blue_protect"), cfg.protected_blue_band);
        load_hue_band(bands->get_as<toml::table>("gray_protect"), cfg.protected_gray_band);
    }
    if (auto *dom = base["dominance"].as_table()) {
        if (auto v = dom->get("green_min_frac")) cfg.green_dominant_min_frac = float(v->value_or(0.4));
        if (auto v = dom->get("red_min_frac"))   cfg.red_dominant_min_frac   = float(v->value_or(0.4));
    }
    if (auto *m = base["metrics"].as_table()) {
        if (auto *e = m->get_as<toml::table>("euclidean")) {
            if (auto v = e->get("space")) cfg.euclidean.space = std::string(v->value_or("Lab"));
            if (auto v = e->get("wL"))    cfg.euclidean.wL = float(v->value_or(1.0));
            if (auto v = e->get("wC"))    cfg.euclidean.wC = float(v->value_or(1.0));
            if (auto v = e->get("wH"))    cfg.euclidean.wH = float(v->value_or(1.0));
        }
        if (auto *c = m->get_as<toml::table>("ciede2000")) {
            if (auto v = c->get("kL")) cfg.ciede2000.kL = float(v->value_or(1.0));
            if (auto v = c->get("kC")) cfg.ciede2000.kC = float(v->value_or(1.0));
            if (auto v = c->get("kH")) cfg.ciede2000.kH = float(v->value_or(1.0));
        }
    }
    if (auto *g = base["golden"].as_table()) {
        if (auto v = g->get("deltaE_mean_max")) cfg.golden.deltaE_mean_max = double(v->value_or(0.5));
        if (auto v = g->get("deltaE_max_max"))  cfg.golden.deltaE_max_max  = double(v->value_or(2.0));
        if (auto v = g->get("require_exact_indices")) cfg.golden.require_exact_indices = bool(v->value_or(false));
    }
    if (auto *mp = base["mapping"].as_table()) {
    if (auto v = mp->get("deltaE_tol"))     cfg.mapping.deltaE_tol   = float(v->value_or(18.0));
    if (auto v = mp->get("hue_strength")) cfg.mapping.hue_strength = float(v->value_or(1.0));
    if (auto v = mp->get("partial_lerp"))   cfg.mapping.partial_lerp = float(v->value_or(1.0));
    if (auto v = mp->get("protect_blue"))   cfg.mapping.protect_blue = bool(v->value_or(true));
    if (auto v = mp->get("protect_gray"))   cfg.mapping.protect_gray = bool(v->value_or(true));
    }

    // ensure we're not blowing up hue mapping
    if (cfg.mapping.deltaE_tol < 0.0f)
        throw std::runtime_error("mapping.deltaE_tol must be >= 0");
    if (cfg.mapping.hue_strength < 0.0f || cfg.mapping.hue_strength > 1.0f)
        throw std::runtime_error("mapping.hue_strength must be in [0,1]");

    if (metric_override.has_value()) {
        auto mfile = root / "metrics" / (metric_override.value() + ".toml");
        if (std::filesystem::exists(mfile)) {
            auto mt = load_table(mfile);
            if (auto *m = mt["metrics"].as_table()) {
                if (auto *e = m->get_as<toml::table>("euclidean")) {
                    if (auto v = e->get("space")) cfg.euclidean.space = std::string(v->value_or("Lab"));
                    if (auto v = e->get("wL"))    cfg.euclidean.wL = float(v->value_or(1.0));
                    if (auto v = e->get("wC"))    cfg.euclidean.wC = float(v->value_or(1.0));
                    if (auto v = e->get("wH"))    cfg.euclidean.wH = float(v->value_or(1.0));
                }
                if (auto *c = m->get_as<toml::table>("ciede2000")) {
                    if (auto v = c->get("kL")) cfg.ciede2000.kL = float(v->value_or(1.0));
                    if (auto v = c->get("kC")) cfg.ciede2000.kC = float(v->value_or(1.0));
                    if (auto v = c->get("kH")) cfg.ciede2000.kH = float(v->value_or(1.0));
                }
            }
        }
    }

    auto clamp01 = [](float x){ return x >= 0.f && x <= 1.f; };
    if (cfg.green_band.center_deg < 0.f || cfg.green_band.center_deg >= 360.f)
        throw std::runtime_error("green_band.center_deg out of range [0,360)");
    if (!clamp01(cfg.green_band.sat_min) || !clamp01(cfg.green_band.val_min))
        throw std::runtime_error("green_band sat_min/val_min must be in [0,1]");
    if (!clamp01(cfg.red_dominant_min_frac) || !clamp01(cfg.green_dominant_min_frac))
        throw std::runtime_error("dominance fractions must be in [0,1]");

    return cfg;
}
