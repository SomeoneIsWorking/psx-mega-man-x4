// SPDX-License-Identifier: AGPL-3.0-or-later
#include "layer_reach.h"

#include "camera_layers.h"
#include "core.h"
#include "debug/stage_warp.h"
#include "render/layer_map.h"

#include <algorithm>

namespace x4::camera_layers {
namespace {

struct Window {
  int x;
  int y;
};

Window windowOf(Core &core, int layer) {
  const std::uint32_t base =
      guest::kCameraLayersAddress + static_cast<std::uint32_t>(layer) * guest::kCameraLayerStride;
  return {core.mem_r16s(base + guest::CameraLayerOffsets::kScrollX),
          core.mem_r16s(base + guest::CameraLayerOffsets::kScrollY)};
}

constexpr std::uint8_t kMemorialHall = 9;
constexpr int kArenaLeft = 672;
constexpr int kArenaRight = 1024;
constexpr int kBackdropLeft = 512;

} // namespace

MapColumns filledColumns(Core &core, int layer) {
  constexpr int kBlock = background::LayerMap::kBlock;
  const background::LayerMap map(core, layer);
  const Window window = windowOf(core, layer);
  MapColumns filled{0, mapWidth(core, layer)};
  if (window.x < 0 || window.y < 0) {
    return filled;
  }
  const int left = window.x / kBlock;
  const int right = (window.x + kScreenWidth - 1) / kBlock;
  for (int row = window.y / kBlock; row <= (window.y + kScreenHeight - 1) / kBlock; ++row) {
    int first = left;
    while (first <= right && map.block(first, row) != 0) {
      ++first;
    }
    if (first <= right) {
      continue;
    }
    int end = first;
    while (map.block(end, row) != 0) {
      ++end;
    }
    first = left;
    while (map.block(first - 1, row) != 0) {
      --first;
    }
    filled.first = std::max(filled.first, first * kBlock);
    filled.end = std::min(filled.end, end * kBlock);
  }
  return filled;
}

bool opensGap(Core &core, int layer, ShiftChange change) {
  if (change.from == change.to) {
    return false;
  }
  const background::LayerMap map(core, layer);
  const Window window = windowOf(core, layer);
  for (int row = window.y / kTile; row <= (window.y + kScreenHeight - 1) / kTile; ++row) {
    for (int column = kTile / 2; column < kScreenWidth; column += kTile) {
      const int at = window.x + column;
      if (map.cell((at - change.from) / kTile, row) != 0 && map.cell((at - change.to) / kTile, row) == 0) {
        return true;
      }
    }
  }
  return false;
}

bool isScreenPicture(Core &core, int layer) {
  if (!isPlacedByStage(core, layer)) {
    return false;
  }
  const background::LayerMap map(core, layer);
  const Window window = windowOf(core, layer);
  if (window.x < 0 || window.y < 0 || window.x % kTile != 0) {
    return false;
  }
  const int left = window.x / kTile;
  const int right = left + kScreenWidth / kTile;
  for (int row = window.y / kTile; row <= (window.y + kScreenHeight - 1) / kTile; ++row) {
    if (map.cell(left, row) == 0 || map.cell(right - 1, row) == 0 || map.cell(left - 1, row) != 0 ||
        map.cell(right, row) != 0) {
      return false;
    }
  }
  return true;
}

bool inHallArena(Core &core) {
  return core.mem_r8(StageWarp::kEngine + StageWarp::kStageOffset) == kMemorialHall &&
         core.mem_r16s(guest::kCameraLayersAddress + guest::CameraLayerOffsets::kBoundMinX) == kArenaLeft;
}

int hallViewOffset(int cameraX) {
  return (kArenaLeft + kArenaRight - kScreenWidth) / 2 - cameraX;
}

int hallBackdropShift(int cameraX, int scrollX) {
  return (scrollX - kBackdropLeft) - (cameraX - kArenaLeft);
}

} // namespace x4::camera_layers
