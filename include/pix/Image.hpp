#pragma once
#include <cstdint>
#include <vector>
#include <span>
#include <filesystem>

namespace pix {

struct Image {
    std::filesystem::path source_path{};
    int width  = 0;
    int height = 0;
    int channels = 4;   // RGBA8
    int stride   = 0;   // bytes per row = width * channels
    std::vector<std::uint8_t> rgba; // row-major, size = height * stride

    static Image from_file(const std::filesystem::path& p); // calls io::load
    void save_as(const std::filesystem::path& p) const;     // calls io::save

    std::filesystem::path with_suffix(std::string_view suffix) const;

    std::span<std::uint8_t> row(int y) {
        return { rgba.data() + std::size_t(y) * std::size_t(stride),
                 std::size_t(stride) };
    }
    std::span<const std::uint8_t> row(int y) const {
        return { rgba.data() + std::size_t(y) * std::size_t(stride),
                 std::size_t(stride) };
    }
};

} // namespace pix
