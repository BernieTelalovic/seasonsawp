#include "pix/IO.hpp"
#include <stdexcept>
#include <string>

#if __has_include(<stb_image.h>) && __has_include(<stb_image_write.h>)
  #define STB_IMAGE_IMPLEMENTATION
  #include <stb_image.h>
  #define STB_IMAGE_WRITE_IMPLEMENTATION
  #include <stb_image_write.h>
  #define SEASONSWAP_HAS_STB 1
#else
  #define SEASONSWAP_HAS_STB 0
#endif

namespace pix::io {

Image load(const std::filesystem::path& p) {
#if SEASONSWAP_HAS_STB
    int w=0,h=0,n=0;
    stbi_uc* data = stbi_load(p.string().c_str(), &w, &h, &n, 4);
    if (!data) throw std::runtime_error(std::string("Failed to load: ") + p.string());
    Image img;
    img.source_path = p;
    img.width=w; img.height=h; img.channels=4; img.stride=w*4;
    img.rgba.assign(data, data + std::size_t(h)*std::size_t(img.stride));
    stbi_image_free(data);
    return img;
#else
    (void)p;
    throw std::runtime_error("stb_image headers not found in external/");
#endif
}

void save(const Image& img, const std::filesystem::path& p) {
#if SEASONSWAP_HAS_STB
    int ok = 0;
    auto ext = p.extension().string();
    if (ext == ".png" || ext == ".PNG") {
        ok = stbi_write_png(p.string().c_str(), img.width, img.height, 4, img.rgba.data(), img.stride);
    } else if (ext == ".jpg" || ext == ".jpeg" || ext == ".JPG" || ext == ".JPEG") {
        ok = stbi_write_jpg(p.string().c_str(), img.width, img.height, 4, img.rgba.data(), 90);
    } else {
        ok = stbi_write_png(p.string().c_str(), img.width, img.height, 4, img.rgba.data(), img.stride);
    }
    if (!ok) throw std::runtime_error(std::string("Failed to save: ") + p.string());
#else
    (void)img; (void)p;
    throw std::runtime_error("stb_image_write headers not found in external/");
#endif
}

} // namespace pix::io
