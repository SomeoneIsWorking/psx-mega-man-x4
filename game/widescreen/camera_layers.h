// SPDX-License-Identifier: AGPL-3.0-or-later
// camera_layers.h - the parallax layers' camera rules (SLUS_005.61 mode tables 0x800F3140 / 0x800F3164, FUN_80027344).
#pragma once

#include "horizontal_margins.h"
#include "title/player_object.h"

#include <array>
#include <cstdint>

class Core;

namespace x4::camera_layers {

// Layer 1 and 2's per-frame dispatch (FUN_80027D40 / FUN_800281E8); 0x800281E8 runs last, after layer 0.
inline constexpr std::uint32_t kLastLayerUpdate = 0x800281E8u;

inline constexpr int kScreenWidth = 320;
inline constexpr int kScreenHeight = 240;
// A map cell: a 16 x 16 pixel tile.
inline constexpr int kTile = 16;

// Columns of layer `layer`'s map up to its last block (+0x4E).
int mapWidth(Core &core, int layer);
// Rows of layer `layer`'s map down to its last block (+0x50).
int mapHeight(Core &core, int layer);

// Columns layer `layer`'s retail packets move so that, with the 4:3 window `viewOffset` columns right of the guest
// camera, the layer is drawn as at camera x + viewOffset: viewOffset - (scroll(x + viewOffset) - scroll(x)). A layer
// that does not loop is held inside its drawn blocks (filledColumns) across the view's widening `beyond`, so near a
// bound it scrolls with the camera instead of showing columns past its art.
int layerShift(Core &core, int layer, int viewOffset, psx::present::HorizontalMargins beyond);

// Whether layer `layer` stands on the world as layer 0 does, `offset` columns apart: layer 0, and a layer in mode 2.
bool followsCamera(Core &core, int layer);

// Whether layer `layer` is enabled and stands where a stage object puts it (mode 5), by no law of the camera.
bool isPlacedByStage(Core &core, int layer);

// layerShift of every layer, layer 0's always 0, and of what is placed on the screen itself: the 4:3 window stands
// off the view's middle by the view offset, and so does a caption centred on it.
struct LayerShifts {
  std::array<int, guest::kCameraLayerCount> layer{};
  int screen = 0;
};
LayerShifts layerShifts(Core &core, int viewOffset, psx::present::HorizontalMargins beyond);
// The shift of an object's layer byte; negative is the screen.
inline int shiftOf(const LayerShifts &shifts, int layer) {
  if (layer < 0) {
    return shifts.screen;
  }
  return layer < static_cast<int>(shifts.layer.size()) ? shifts.layer[static_cast<std::size_t>(layer)] : 0;
}

// A layer's loop blocks (+0x4D first, +0x4E last): its map repeats between them. FUN_8002771C starts every layer on
// the whole map (0 and the row width - 1), so only a stage object that set other loop blocks makes it repeat.
class LoopBlocks {
public:
  LoopBlocks(Core &core, int layer);

  bool loops() const {
    return loops_;
  }
  // The map column (tiles) `column` reads: FUN_80027344's block wrap on a looping layer, itself otherwise.
  int wrap(int column) const;

private:
  int first_;
  int last_;
  bool loops_;
};

} // namespace x4::camera_layers
