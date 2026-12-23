#include "text_fonts.h"

#include "core.h"

namespace x4::text_fonts {

std::optional<std::uint8_t> Glyphs::glyphFont(std::uint32_t packet) const {
  constexpr std::uint32_t kSprite16 = 0x7Du; // GP0 7Dh, or 7Fh semi-transparent
  constexpr std::uint32_t kSemiTransparent = 0x02u;
  constexpr std::uint32_t kFirstClut = 0x7800u;
  constexpr std::uint32_t kLastClut = 0x7805u;
  const std::uint32_t command = core_.mem_r32(packet + 4u) >> 24;
  const std::uint32_t texel = core_.mem_r32(packet + 12u);
  const std::uint32_t clut = texel >> 16;
  const std::uint32_t v = (texel >> 8) & 0xFFu;
  if ((command & ~kSemiTransparent) != kSprite16 || clut < kFirstClut || clut > kLastClut || v >= kEndRow) {
    return std::nullopt;
  }
  return v < kTextRow ? kTall : v < kMenuRow ? kText : kMenu;
}

} // namespace x4::text_fonts
