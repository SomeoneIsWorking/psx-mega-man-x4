// SPDX-License-Identifier: AGPL-3.0-or-later
#include "layer_map.h"

#include "background_tiles.h"
#include "core.h"

namespace x4::background {
namespace {

constexpr int kBlockShift = 4; // tiles per block
constexpr std::uint32_t kTileInBlock = 15u;
constexpr std::uint32_t kBlockBytesShift = 9u; // 16 x 16 cells of a u16

} // namespace

LayerMap::LayerMap(Core &core, int layer) : core_(core), blockColumns_(core.mem_r8(kMapRowBlocks)) {
  const std::uint32_t bytes = core.mem_r16(kLayerMapBytes);
  blocks_ = core.mem_r32(kMapBase) + static_cast<std::uint32_t>(layer) * bytes;
  blockRows_ = blockColumns_ > 0 ? static_cast<int>(bytes) / blockColumns_ : 0;
}

std::uint8_t LayerMap::block(int column, int row) const {
  if (column < 0 || column >= blockColumns_ || row < 0 || row >= blockRows_) {
    return 0;
  }
  const std::uint8_t block = core_.mem_r8(blocks_ + static_cast<std::uint32_t>(row * blockColumns_ + column));
  const std::uint32_t pool = (core_.mem_r32(kTileAttributes) - core_.mem_r32(kTilePool)) >> kBlockBytesShift;
  return block < pool ? block : std::uint8_t{0};
}

// block map byte, then the u16 cell of that block's 16 x 16 tile page (@ 0x80027518, 0x80027584).
std::uint16_t LayerMap::cell(int column, int row) const {
  const std::uint32_t page = static_cast<std::uint32_t>(block(column >> kBlockShift, row >> kBlockShift))
                             << kBlockBytesShift;
  return core_.mem_r16(core_.mem_r32(kTilePool) + page + (static_cast<std::uint32_t>(row) & kTileInBlock) * 32u +
                       (static_cast<std::uint32_t>(column) & kTileInBlock) * 2u);
}

} // namespace x4::background
