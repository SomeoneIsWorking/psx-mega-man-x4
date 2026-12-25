#include "player_two_hud.h"

#include "coop.h"
#include "counterpart.h"
#include "ui_tiles.h"

#include "arena_packets.h"
#include "core.h"

#include <cstdlib>
#include <lucent/log.h>
#include <optional>
#include <vector>

namespace x4::coop {
namespace {

constexpr std::uint32_t kSpriteCursor = 0x1F800108u;
constexpr std::uint32_t kModeCursor = 0x1F80010Cu;
constexpr std::uint32_t kBarCursor = 0x1F800110u;
constexpr std::uint32_t kSpriteBytes = 16u; // SPRT_16: tag, color, xy, uv + CLUT
constexpr std::uint32_t kModeBytes = 8u;    // tag, 0xE1 draw mode with the texture page
constexpr std::uint32_t kBarBytes = 24u;    // POLY_F4: tag, color, four xy
constexpr std::uint32_t kTpageMask = 0x1Fu;
// GP0 words after the tag: SPRT_16 colour, xy, uv + CLUT; the draw mode's E1; POLY_F4 colour then four xy.
constexpr std::size_t kSpriteXy = 1u;
constexpr std::size_t kSpriteUvClut = 2u;
constexpr std::size_t kModeWord = 0u;
constexpr std::size_t kBarFirstCorner = 1u;

// An xy word kGaugeDrop rows lower.
std::uint32_t dropped(std::uint32_t xy) {
  const auto y = static_cast<std::uint16_t>((xy >> 16) + static_cast<std::uint32_t>(kGaugeDrop));
  return (xy & 0xFFFFu) | (static_cast<std::uint32_t>(y) << 16);
}

} // namespace

HudArenas hudArenas(Core &core) {
  return {.sprites = core.mem_r32(kSpriteCursor), .modes = core.mem_r32(kModeCursor), .bars = core.mem_r32(kBarCursor)};
}

void placeHud(Core &core, const Counterpart &counterpart, UiTiles &tiles, const HudArenas &before) {
  const HudArenas after = hudArenas(core);
  if ((after.sprites - before.sprites) / kSpriteBytes != (after.modes - before.modes) / kModeBytes) {
    lucent::error("x4-coop", "player 2's HUD sprites and draw modes differ in count");
    std::abort();
  }
  std::uint32_t modeAddress = before.modes;
  for (std::uint32_t spriteAddress = before.sprites; spriteAddress < after.sprites;
       spriteAddress += kSpriteBytes, modeAddress += kModeBytes) {
    const arena::Packet sprite{spriteAddress};
    std::vector<std::uint32_t> spriteWords = arena::words(core, sprite);
    spriteWords[kSpriteXy] = dropped(spriteWords[kSpriteXy]);
    const std::uint32_t uv = spriteWords[kSpriteUvClut] & 0xFFFFu;
    const auto clut = static_cast<std::uint16_t>(spriteWords[kSpriteUvClut] >> 16);
    spriteWords[kSpriteUvClut] = uv | (static_cast<std::uint32_t>(playerTwoClut(clut)) << 16);
    const arena::Packet mode{modeAddress};
    std::vector<std::uint32_t> modeWords = arena::words(core, mode);
    const Texel tile{.page = modeWords[kModeWord] & kTpageMask, .u = uv & 0xFFu, .v = uv >> 8};
    if (const std::optional<Texel> copy = tiles.copyOf(core, counterpart, tile)) {
      spriteWords[kSpriteUvClut] = (spriteWords[kSpriteUvClut] & 0xFFFF0000u) | (copy->v << 8) | copy->u;
      modeWords[kModeWord] = (modeWords[kModeWord] & ~kTpageMask) | copy->page;
      arena::replace(core, mode, modeWords);
    }
    arena::replace(core, sprite, spriteWords);
  }
  for (std::uint32_t barAddress = before.bars; barAddress < after.bars; barAddress += kBarBytes) {
    const arena::Packet bar{barAddress};
    std::vector<std::uint32_t> barWords = arena::words(core, bar);
    for (std::size_t corner = kBarFirstCorner; corner < barWords.size(); ++corner) {
      barWords[corner] = dropped(barWords[corner]);
    }
    arena::replace(core, bar, barWords);
  }
}

} // namespace x4::coop
