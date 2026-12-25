// SPDX-License-Identifier: AGPL-3.0-or-later
#include "camera_layers.h"

#include "core.h"
#include "debug/stage_warp.h"
#include "layer_reach.h"
#include "title/player_object.h"

#include <algorithm>
#include <optional>

namespace x4::camera_layers {
namespace {

using guest::CameraLayerOffsets;

// +0x44: the layer's dispatch runs only while set (FUN_80027850 / FUN_80027D40 / FUN_800281E8). The player's
// spawn (FUN_80035240) clears all three and its landing (FUN_800358A4) sets all three, so while layer 0's is clear
// the camera is held and every layer still stands at its own term of the held camera.
constexpr std::uint32_t kFollows = 0x44u;
// +0x4D: first loop block (u8); +0x4E (kMapRightBlock) is the last.
constexpr std::uint32_t kLoopFirstBlock = 0x4Du;
// Blocks per map row (lbu @ 0x80026538); FUN_8002771C's default last loop block is this - 1.
constexpr std::uint32_t kMapRowBlocks = 0x80172224u;
constexpr int kBlockShift = 4; // tiles per 256-pixel block
constexpr int kMapBlock = 256;

std::uint32_t layerAddress(int layer) {
  return guest::kCameraLayersAddress + static_cast<std::uint32_t>(layer) * guest::kCameraLayerStride;
}

// The camera term of a layer's x for its mode; the stage's +0x40 offset cancels in a difference. Modes 1-8 of both
// tables (FUN_80027EE8.., FUN_80028390..; 2 is FUN_80028070 / FUN_80028518), with retail's arithmetic shifts.
enum class ScrollMode : std::uint8_t {
  Pick = 0,
  Half = 1,
  Camera = 2,
  Quarter = 3,
  HalfAgain = 4,
  Owned = 5, // FUN_800285E0 leaves the layer where its owner put it
  ThreeQuarters = 6,
  FiveQuarters = 7,
  ThreeHalves = 8,
};

std::optional<int> cameraTerm(ScrollMode mode, int camera) {
  switch (mode) {
  case ScrollMode::Half:
  case ScrollMode::HalfAgain:
    return camera >> 1;
  case ScrollMode::Camera:
    return camera;
  case ScrollMode::Quarter:
    return camera >> 2;
  case ScrollMode::ThreeQuarters:
    return (camera >> 1) + (camera >> 2);
  case ScrollMode::FiveQuarters:
    return camera + (camera >> 2);
  case ScrollMode::ThreeHalves:
    return camera + (camera >> 1);
  case ScrollMode::Pick:
  case ScrollMode::Owned:
    return std::nullopt;
  }
  return std::nullopt;
}

int floorDiv(int value, int divisor) {
  const int quotient = value / divisor;
  return (value % divisor != 0 && (value < 0) != (divisor < 0)) ? quotient - 1 : quotient;
}

// +0x40: the layer's base x, the stage's own.
constexpr std::uint32_t kBaseX = 0x40u;

// The camera term of a layer a stage object moves (mode 5). Web Spider's part 1 is the only owner: its stage object
// walks layer 1 at three halves of the camera over the jungle (0x800D8FDC, 0x800D9008) and at three quarters past
// x 0x960 before the boss (0x800D910C, 0x800D9138), told apart by the base each writes.
constexpr std::uint8_t kWebSpider = 1;
constexpr std::uint8_t kWebSpiderJungle = 1;
constexpr int kJungleBase = 0x28;
constexpr int kApproachBase = 0xB60;
constexpr int kApproachStart = 0x960;

std::optional<int> ownedTerm(Core &core, int layer, int camera) {
  if (layer != 1 || core.mem_r8(StageWarp::kEngine + StageWarp::kStageOffset) != kWebSpider ||
      core.mem_r8(StageWarp::kEngine + StageWarp::kPartOffset) != kWebSpiderJungle) {
    return std::nullopt;
  }
  switch (core.mem_r16s(layerAddress(layer) + kBaseX)) {
  case kJungleBase:
    return camera + (camera >> 1);
  case kApproachBase: {
    const int half = static_cast<std::int16_t>(camera - kApproachStart) >> 1;
    return half + (half >> 1);
  }
  default:
    return std::nullopt;
  }
}

} // namespace

namespace {

// The parallax shift of a layer that scrolls with the camera; none for a detached layer or
// one whose owner's law is not known.
std::optional<int> parallaxShift(Core &core, int layer, int viewOffset) {
  const std::uint32_t base = layerAddress(layer);
  const int camera = core.mem_r16s(guest::kCameraLayersAddress + CameraLayerOffsets::kScrollX);
  const auto mode = static_cast<ScrollMode>(core.mem_r8(base + CameraLayerOffsets::kMode));
  const auto term = [&](int x) {
    return mode == ScrollMode::Owned ? ownedTerm(core, layer, x) : cameraTerm(mode, x);
  };
  const std::optional<int> now = term(camera);
  const std::optional<int> viewed = term(static_cast<std::int16_t>(camera + viewOffset));
  const bool detached = core.mem_r8(base + kFollows) == 0 && core.mem_r8(layerAddress(0) + kFollows) != 0;
  if (detached || !now || !viewed) {
    return std::nullopt;
  }
  return viewOffset - (*viewed - *now);
}

} // namespace

bool followsCamera(Core &core, int layer) {
  return layer == 0 ||
         static_cast<ScrollMode>(core.mem_r8(layerAddress(layer) + CameraLayerOffsets::kMode)) == ScrollMode::Camera;
}

bool isPlacedByStage(Core &core, int layer) {
  const std::uint32_t base = layerAddress(layer);
  return core.mem_r8(base + CameraLayerOffsets::kEnabled) != 0 &&
         static_cast<ScrollMode>(core.mem_r8(base + CameraLayerOffsets::kMode)) == ScrollMode::Owned &&
         !ownedTerm(core, layer, 0);
}

int mapWidth(Core &core, int layer) {
  return (core.mem_r8(layerAddress(layer) + CameraLayerOffsets::kMapRightBlock) + 1) * kMapBlock;
}

int mapHeight(Core &core, int layer) {
  return (core.mem_r8(layerAddress(layer) + CameraLayerOffsets::kMapBottomBlock) + 1) * kMapBlock;
}

int layerShift(Core &core, int layer, int viewOffset, psx::present::HorizontalMargins beyond) {
  if (layer <= 0) {
    return 0;
  }
  const std::optional<int> parallax = parallaxShift(core, layer, viewOffset);
  if (!parallax) {
    return viewOffset;
  }
  if (inHallArena(core)) {
    return hallBackdropShift(core.mem_r16s(guest::kCameraLayersAddress + CameraLayerOffsets::kScrollX),
                             core.mem_r16s(layerAddress(layer) + CameraLayerOffsets::kScrollX));
  }
  const int shift = *parallax;
  if (LoopBlocks(core, layer).loops()) {
    return shift;
  }
  const std::uint32_t base = layerAddress(layer);
  const int scroll = core.mem_r16s(base + CameraLayerOffsets::kScrollX);
  const auto held = [&](const MapColumns &columns) -> std::optional<int> {
    const int lo = beyond.right + kScreenWidth + scroll - columns.end;
    const int hi = scroll - beyond.left - columns.first;
    return lo <= hi ? std::optional<int>(std::clamp(shift, lo, hi)) : std::nullopt;
  };
  const int inMap = held({0, mapWidth(core, layer)}).value_or(shift);
  if (followsCamera(core, layer)) {
    return inMap;
  }
  const int inArt = held(filledColumns(core, layer)).value_or(inMap);
  return opensGap(core, layer, {inMap, inArt}) ? inMap : inArt;
}

LayerShifts layerShifts(Core &core, int viewOffset, psx::present::HorizontalMargins beyond) {
  LayerShifts shifts{.screen = viewOffset};
  for (std::size_t layer = 0; layer < shifts.layer.size(); ++layer) {
    shifts.layer[layer] = layerShift(core, static_cast<int>(layer), viewOffset, beyond);
  }
  return shifts;
}

LoopBlocks::LoopBlocks(Core &core, int layer)
    : first_(static_cast<int>(core.mem_r8(layerAddress(layer) + kLoopFirstBlock))),
      last_(static_cast<int>(core.mem_r8(layerAddress(layer) + CameraLayerOffsets::kMapRightBlock))),
      loops_(first_ != 0 || static_cast<std::uint32_t>(last_) + 1u != core.mem_r8(kMapRowBlocks)) {}

int LoopBlocks::wrap(int column) const {
  const int span = last_ - first_ + 1;
  const int block = floorDiv(column, 1 << kBlockShift);
  if (!loops_ || span <= 0 || (block >= first_ && block <= last_)) {
    return column;
  }
  const int wrapped = first_ + ((block - first_) % span + span) % span;
  return column + (wrapped - block) * (1 << kBlockShift);
}

} // namespace x4::camera_layers
