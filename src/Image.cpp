#include "pix/Image.hpp"
#include "pix/IO.hpp"
#include <stdexcept>

using namespace pix;

Image Image::from_file(const std::filesystem::path& p) {
    return io::load(p);
}
void Image::save_as(const std::filesystem::path& p) const {
    io::save(*this, p);
}
std::filesystem::path Image::with_suffix(std::string_view suffix) const {
    std::filesystem::path out = source_path;
    auto stem = out.stem().string();
    auto ext  = out.extension().string();
    out.replace_filename(stem + std::string(suffix) + ext);
    return out;
}
