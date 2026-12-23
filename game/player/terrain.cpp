// SPDX-License-Identifier: AGPL-3.0-or-later
#include "player/terrain.h"

#include "background_tiles.h"
#include "core.h"

namespace x4 {
namespace {

constexpr int kTile = 16;
constexpr int kBlock = 256; // pixels of a map block
constexpr std::uint32_t kBlockTileBytes = 512u;
constexpr std::uint32_t kTileRowBytes = 32u;
constexpr std::uint16_t kCellTile = 0x3FFFu;
// Attributes as the body's tests read them (0x8002CF98, 0x8002D41C, 0x8002D6BC).
constexpr std::uint8_t kFirstSlope = 0x01u;
constexpr std::uint8_t kLastSlope = 0x1Cu;
constexpr std::uint8_t kLedge = 0x21u;
constexpr std::uint8_t kOneWay = 0x22u;
constexpr std::uint8_t kRock = 0x38u;
constexpr std::uint8_t kSlickRock = 0x39u;
constexpr std::uint8_t kRock2 = 0x3Au;
constexpr std::uint8_t kRock3 = 0x3Cu;
constexpr std::uint8_t kSpikes = 0x3Eu;
constexpr std::uint8_t kSpikes2 = 0x3Fu;
// Floor wanted to either side of a standing body, and how far spikes stay from its feet.
constexpr int kFooting = 12;
constexpr int kSpikeDistance = 32;
constexpr std::uint32_t kBox = 0x68u;

} // namespace

TerrainBox TerrainBox::of(Core &core, std::uint32_t object) {
  const std::uint32_t box = core.mem_r32(object + kBox);
  if (box == 0) {
    return {};
  }
  return {.offsetX = static_cast<std::int8_t>(core.mem_r8(box)),
          .offsetY = static_cast<std::int8_t>(core.mem_r8(box + 1u)),
          .halfWidth = core.mem_r8(box + 2u),
          .halfHeight = core.mem_r8(box + 3u)};
}

std::uint8_t Terrain::attribute(WorldPoint point) const {
  const int rowBlocks = core_.mem_r8(background::kMapRowBlocks);
  const int layerBlocks = core_.mem_r16(background::kLayerMapBytes);
  if (point.x < 0 || point.y < 0 || point.x / kBlock >= rowBlocks) {
    return 0;
  }
  const int index = point.y / kBlock * rowBlocks + point.x / kBlock;
  if (index >= layerBlocks) {
    return 0;
  }
  const std::uint32_t block = core_.mem_r8(core_.mem_r32(background::kMapBase) + static_cast<std::uint32_t>(index));
  if (block == 0) {
    return 0;
  }
  const auto row = static_cast<std::uint32_t>(point.y % kBlock / kTile);
  const auto column = static_cast<std::uint32_t>(point.x % kBlock / kTile);
  const std::uint32_t cell =
      core_.mem_r16(core_.mem_r32(background::kTilePool) + block * kBlockTileBytes + row * kTileRowBytes + column * 2u);
  return core_.mem_r8(core_.mem_r32(background::kTileAttributes) + (cell & kCellTile) * 4u);
}

bool Terrain::solid(WorldPoint point) const {
  switch (attribute(point)) {
  case kRock:
  case kSlickRock:
  case kRock2:
  case kRock3:
    return true;
  default:
    return false;
  }
}

bool Terrain::deadly(WorldPoint point) const {
  const std::uint8_t tile = attribute(point);
  return tile == kSpikes || tile == kSpikes2;
}

bool Terrain::floor(WorldPoint point) const {
  const std::uint8_t tile = attribute(point);
  return solid(point) || tile == kLedge || tile == kOneWay || (tile >= kFirstSlope && tile <= kLastSlope);
}

bool Terrain::standable(WorldPoint point, const TerrainBox &box) const {
  const int feet = box.feet(point.y);
  for (const int side : {-kFooting, 0, kFooting}) {
    // A body on a slope stands inside the slope's tile.
    if (!floor({point.x + side, feet}) && !floor({point.x + side, feet - 1}) && !floor({point.x + side, feet + 4})) {
      return false;
    }
  }
  const int top = feet - 2 * box.halfHeight;
  for (int y = top; y < feet - 4; y += kTile / 2) {
    for (const int x : {point.x - box.halfWidth, point.x, point.x + box.halfWidth - 1}) {
      if (solid({x, y}) || deadly({x, y})) {
        return false;
      }
    }
  }
  for (int x = point.x - kSpikeDistance; x <= point.x + kSpikeDistance; x += kTile) {
    if (deadly({x, feet - 1}) || deadly({x, feet})) {
      return false;
    }
  }
  return true;
}

} // namespace x4
