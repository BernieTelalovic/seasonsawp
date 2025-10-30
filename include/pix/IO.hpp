#pragma once
#include <filesystem>
#include "pix/Image.hpp"

namespace pix::io {
Image load(const std::filesystem::path& p);                 // may throw
void   save(const Image& img, const std::filesystem::path& p); // may throw
} // namespace pix::io
