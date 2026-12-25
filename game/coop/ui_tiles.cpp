#include "ui_tiles.h"

#include "coop.h"
#include "counterpart.h"

#include "core.h"
#include "gpu_device.h"

#include <algorithm>
#include <array>
#include <lucent/log.h>

namespace x4::coop {
namespace {

constexpr std::int32_t kPageWidth = 64; // VRAM halfwords per 4-bit texture page
constexpr std::int32_t kPageHeight = 256;
constexpr std::int32_t kTileTexels = 16;
constexpr std::int32_t kTileWidth = 4; // halfwords of a 4-bit 16-texel row
constexpr std::uint32_t kTexelsPerHalfword = 4u;
constexpr std::uint32_t kPageMask = 0x1Fu;
// The copies: texture page 5 below both players' rows, and the last 64 rows of page 31, which no stage fills. The outer
// columns stay empty, because a mirrored piece starts one texel left of its tile.
struct CopyArea {
  std::uint32_t page;
  std::uint32_t top;
  std::size_t rowsDown;
};
constexpr std::array<CopyArea, 2> kCopyAreas{
    {{.page = 5u, .top = 128u, .rowsDown = 3u}, {.page = 31u, .top = 192u, .rowsDown = 4u}}};
constexpr std::uint32_t kCopyLeft = 16u;
constexpr std::size_t kCopiesAcross = 14u;
constexpr std::size_t kCopyCount = kCopiesAcross * (kCopyAreas[0].rowsDown + kCopyAreas[1].rowsDown);
// A built field is walked during the next one, so its tiles stay for two.
constexpr std::uint64_t kFieldsHeld = 2u;

// An object piece's GP0 words after the tag. SPRT_16: colour, xy, uv + CLUT, its page in the draw mode beside it;
// POLY_FT4: colour, then four of xy and uv, the first uv with the CLUT and the second with the page.
constexpr std::uint32_t kPolygonClass = 1u; // top three bits of the command
constexpr std::size_t kUvClut = 2u;
constexpr std::size_t kUvPage = 4u;
constexpr std::array<std::size_t, 1> kSpriteUvs{kUvClut};
constexpr std::array<std::size_t, 4> kPolygonUvs{kUvClut, kUvPage, 6u, 8u};
constexpr std::uint32_t kModeBytes = 8u;

Texel copyPlace(std::size_t index) {
  const std::size_t row = index / kCopiesAcross;
  const bool first = row < kCopyAreas[0].rowsDown;
  const CopyArea &area = kCopyAreas[first ? 0u : 1u];
  const std::size_t rowInArea = first ? row : row - kCopyAreas[0].rowsDown;
  return {.page = area.page,
          .u = kCopyLeft + static_cast<std::uint32_t>(index % kCopiesAcross) * kTileTexels,
          .v = area.top + static_cast<std::uint32_t>(rowInArea) * kTileTexels};
}

std::int32_t vramX(Texel texel) {
  return static_cast<std::int32_t>(texel.page & 0xFu) * kPageWidth +
         static_cast<std::int32_t>(texel.u / kTexelsPerHalfword);
}

std::int32_t vramY(Texel texel) {
  return static_cast<std::int32_t>(texel.page >> 4) * kPageHeight + static_cast<std::int32_t>(texel.v);
}

// The first texel of the tile a piece's corners span: a mirrored one spans a texel less on its low side and one
// ending at a page's edge stops there, so its middle names the tile.
Texel tileOf(std::span<const std::uint32_t> words, std::span<const std::size_t> uvs, std::uint32_t page) {
  std::uint32_t lowU = 0xFFu;
  std::uint32_t lowV = 0xFFu;
  std::uint32_t highU = 0;
  std::uint32_t highV = 0;
  for (const std::size_t uv : uvs) {
    lowU = std::min(lowU, words[uv] & 0xFFu);
    highU = std::max(highU, words[uv] & 0xFFu);
    lowV = std::min(lowV, (words[uv] >> 8) & 0xFFu);
    highV = std::max(highV, (words[uv] >> 8) & 0xFFu);
  }
  return {.page = page, .u = ((lowU + highU) / 2u) & ~0xFu, .v = ((lowV + highV) / 2u) & ~0xFu};
}

} // namespace

std::optional<Texel> UiTiles::copyOf(Core &core, const Counterpart &counterpart, Texel source) {
  const std::int32_t x = vramX(source);
  const std::int32_t y = vramY(source);
  std::vector<std::uint16_t> pixels;
  pixels.reserve(static_cast<std::size_t>(kTileWidth) * kTileTexels);
  bool differs = false;
  for (std::int32_t row = 0; row < kTileTexels; ++row) {
    for (std::int32_t column = 0; column < kTileWidth; ++column) {
      const std::optional<UiPixel> pixel = counterpart.uiPixel(x + column, y + row);
      if (!pixel) {
        return std::nullopt;
      }
      differs = differs || pixel->lent != pixel->resident;
      pixels.push_back(pixel->lent);
    }
  }
  if (!differs) {
    return std::nullopt;
  }
  auto tile = std::find_if(tiles_.begin(), tiles_.end(), [&](const Tile &held) {
    return held.x == x && held.y == y;
  });
  if (tile != tiles_.end()) {
    tile->used = field_;
    return copyPlace(static_cast<std::size_t>(tile - tiles_.begin()));
  }
  if (tiles_.size() < kCopyCount) {
    tile = tiles_.insert(tiles_.end(), Tile{});
  } else {
    tile = std::min_element(tiles_.begin(), tiles_.end(), [](const Tile &left, const Tile &right) {
      return left.used < right.used;
    });
    if (tile->used + kFieldsHeld > field_) {
      if (!fullReported_) {
        lucent::warn("x4-coop", "player 2 draws more than {} tiles at once; the rest use player 1's", kCopyCount);
        fullReported_ = true;
      }
      return std::nullopt;
    }
  }
  *tile = {.x = x, .y = y, .used = field_};
  const Texel place = copyPlace(static_cast<std::size_t>(tile - tiles_.begin()));
  core.gpuDevice().loadImage({.x = vramX(place), .y = vramY(place), .width = kTileWidth, .height = kTileTexels},
                             pixels,
                             core.owners.port(psx::present::WriterKind::LoadImage));
  return place;
}

void UiTiles::redirectPieces(Core &core, const Counterpart &counterpart, const arena::Positions &before) {
  arena::Packet mode{before[1]};
  arena::forEachObjectPieceSince(core, before, [&](arena::Packet piece) {
    std::vector<std::uint32_t> words = arena::words(core, piece);
    std::vector<std::uint32_t> modeWords = arena::words(core, mode);
    const bool polygon = (words[0] >> 29) == kPolygonClass;
    const std::span<const std::size_t> uvs =
        polygon ? std::span<const std::size_t>(kPolygonUvs) : std::span<const std::size_t>(kSpriteUvs);
    const std::uint32_t page = (polygon ? words[kUvPage] >> 16 : modeWords[0]) & kPageMask;
    const Texel tile = tileOf(words, uvs, page);
    const std::uint32_t clut = playerTwoClut(static_cast<std::uint16_t>(words[kUvClut] >> 16));
    words[kUvClut] = (words[kUvClut] & 0xFFFFu) | (clut << 16);
    if (const std::optional<Texel> copy = copyOf(core, counterpart, tile)) {
      for (const std::size_t uv : uvs) {
        const std::uint32_t u = (words[uv] & 0xFFu) + copy->u - tile.u;
        const std::uint32_t v = ((words[uv] >> 8) & 0xFFu) + copy->v - tile.v;
        words[uv] = (words[uv] & 0xFFFF0000u) | (v << 8) | u;
      }
      if (polygon) {
        words[kUvPage] = (words[kUvPage] & ~(kPageMask << 16)) | (copy->page << 16);
      } else {
        modeWords[0] = (modeWords[0] & ~kPageMask) | copy->page;
        arena::replace(core, mode, modeWords);
      }
    }
    arena::replace(core, piece, words);
    mode.address += kModeBytes;
  });
}

} // namespace x4::coop
