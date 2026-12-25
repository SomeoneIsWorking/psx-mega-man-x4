// SPDX-License-Identifier: AGPL-3.0-or-later
#include "map_continuation.h"

#include "background_tiles.h"
#include "camera_layers.h"
#include "core.h"
#include "device_vram.h"
#include "gpu_device.h"
#include "player_object.h"

#include <algorithm>
#include <array>
#include <bit>
#include <limits>

namespace x4::background {
namespace {

using guest::CameraLayerOffsets;

constexpr int kTile = camera_layers::kTile;
constexpr int kBlockTiles = 16;
constexpr int kBlockShift = 4;
constexpr std::uint32_t kBlockBytesShift = 9u; // 16 x 16 cells of a u16
// Bucket b's page: 4bpp at (64 * (5 + b), 256), four texels a VRAM word.
constexpr int kPageWords = 64;
constexpr int kFirstPage = 5;
constexpr int kPageY = 256;
constexpr int kTexelsPerWord = 4;
constexpr int kClutEntries = 16;

} // namespace

MapContinuation::MapContinuation(Core &core, int layer)
    : core_(core), layer_(layer), firstInside_(std::numeric_limits<int>::min()),
      lastInside_(std::numeric_limits<int>::max()) {
  if (!camera_layers::followsCamera(core, layer) || camera_layers::LoopBlocks(core, layer).loops()) {
    return;
  }
  const std::uint32_t camera = guest::kCameraLayersAddress;
  const std::uint32_t base = camera + static_cast<std::uint32_t>(layer) * guest::kCameraLayerStride;
  const int offset =
      core.mem_r16s(base + CameraLayerOffsets::kScrollX) - core.mem_r16s(camera + CameraLayerOffsets::kScrollX);
  const int left = core.mem_r16s(camera + CameraLayerOffsets::kBoundMinX) + offset;
  const int right = core.mem_r16s(camera + CameraLayerOffsets::kBoundMaxX) + camera_layers::kScreenWidth + offset;
  firstInside_ = left >> kBlockShift;
  lastInside_ = (right + kTile - 1) >> kBlockShift;
}

std::uint8_t MapContinuation::block(int column, int row) const {
  const std::uint32_t rowBlocks = core_.mem_r8(kMapRowBlocks);
  const std::uint32_t layerBytes = core_.mem_r16(kLayerMapBytes);
  const std::uint8_t block = core_.mem_r8(core_.mem_r32(kMapBase) + static_cast<std::uint32_t>(layer_) * layerBytes +
                                          static_cast<std::uint32_t>(row >> kBlockShift) * rowBlocks +
                                          static_cast<std::uint32_t>(column >> kBlockShift));
  // Where the retail view never comes, a map may name blocks past its pool, which the attribute table follows.
  const std::uint32_t blocks = (core_.mem_r32(kTileAttributes) - core_.mem_r32(kTilePool)) >> kBlockBytesShift;
  return block < blocks ? block : std::uint8_t{0};
}

// block map byte, then the u16 cell of that block's 16 x 16 tile page (@ 0x80027518, 0x80027584).
std::uint16_t MapContinuation::mapCell(int column, int row) const {
  constexpr std::uint32_t kMask = kBlockTiles - 1;
  return core_.mem_r16(core_.mem_r32(kTilePool) + (static_cast<std::uint32_t>(block(column, row)) << kBlockBytesShift) +
                       (static_cast<std::uint32_t>(row) & kMask) * 32u +
                       (static_cast<std::uint32_t>(column) & kMask) * 2u);
}

bool MapContinuation::opaque(std::uint16_t cell) {
  if (cell == 0) {
    return false;
  }
  const auto known = std::find_if(opaque_.begin(), opaque_.end(), [cell](const auto &seen) {
    return seen.first == cell;
  });
  if (known != opaque_.end()) {
    return known->second;
  }
  const TileSource source = tileSource(core_, cell);
  const psx::gpu::DeviceVram vram = core_.gpuDevice().vram();
  std::array<std::uint16_t, kClutEntries> clut{};
  vram.read({static_cast<int>(source.clut & 0x3Fu) * kClutEntries, static_cast<int>(source.clut >> 6), kClutEntries, 1},
            clut);
  std::array<std::uint16_t, static_cast<std::size_t>(kTile / kTexelsPerWord * kTile)> texels{};
  vram.read({(kFirstPage + source.bucket) * kPageWords + static_cast<int>(source.u) / kTexelsPerWord,
             kPageY + static_cast<int>(source.v),
             kTile / kTexelsPerWord,
             kTile},
            texels);
  const bool full = std::all_of(texels.begin(), texels.end(), [&clut](std::uint16_t word) {
    return clut[word & 0xFu] != 0 && clut[(word >> 4) & 0xFu] != 0 && clut[(word >> 8) & 0xFu] != 0 &&
           clut[word >> 12] != 0;
  });
  opaque_.emplace_back(cell, full);
  return full;
}

std::uint16_t MapContinuation::cell(int column, int row) {
  if ((column >= firstInside_ && column < lastInside_) || block(column, row) != 0) {
    return mapCell(column, row);
  }
  int edge = (row >> kBlockShift << kBlockShift) - 1; // the last row above the empty block
  while (edge >= 0 && block(column, edge) == 0) {
    edge -= kBlockTiles;
  }
  if (edge < 0) {
    return 0;
  }
  unsigned filled = 0;
  while (filled < kBlockTiles && opaque(mapCell(column, edge - static_cast<int>(filled)))) {
    ++filled;
  }
  if (filled == 0) {
    return 0;
  }
  // The art repeats at powers of two inside a block.
  const int period = static_cast<int>(std::bit_floor(filled));
  return mapCell(column, edge - period + 1 + (row - edge - 1) % period);
}

} // namespace x4::background
