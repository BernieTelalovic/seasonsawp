#pragma once
#include <cstdint>
#include <tuple>

namespace pix::color {

struct RGBf { float r, g, b; };       // 0..1
struct HSVf { float h, s, v; };       // h in [0,360), s,v in [0,1]
struct LABf { float L, a, b; };       // CIE Lab (D65)

RGBf  u8_to_rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b);
std::tuple<std::uint8_t,std::uint8_t,std::uint8_t> rgb_to_u8(RGBf rgb);

HSVf  rgb_to_hsv(RGBf rgb);
RGBf  hsv_to_rgb(HSVf hsv);

LABf  rgb_to_lab(RGBf rgb); // via sRGB->XYZ(D65)->Lab
float deltaE_euclidean(LABf a, LABf b);
float deltaE_ciede2000(LABf a, LABf b); 
float deltaE_ciede2000_weighted(LABf a, LABf b, float kL, float kC, float kH); 

} // namespace pix::color
