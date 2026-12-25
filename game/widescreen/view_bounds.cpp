#include "view_bounds.h"

#include "camera_layers.h"
#include "core.h"
#include "debug/stage_warp.h"
#include "layer_reach.h"
#include "title/player_object.h"

#include <algorithm>
#include <cstdlib>

namespace x4::view_bounds {
namespace {

// s8 +0x47: how far FUN_80028690 lets a moving bound carry the camera per frame.
constexpr std::uint32_t kBoundStep = 0x47u;

int toward(int value, int target, int step) {
  return value < target ? std::min(target, value + step) : std::max(target, value - step);
}

// The offset nearest 0 of those that keep the wide view inside `reach` columns each side of the window, or when the
// reach is narrower than the view, of those that keep all of it in view.
int split(psx::present::HorizontalMargins reach, int margin) {
  const int lo = margin - reach.left;
  const int hi = reach.right - margin;
  return std::clamp(0, std::min(lo, hi), std::max(lo, hi));
}

// The view moves toward the window standing `target` columns right of the camera no faster than the camera moved
// plus +0x47, and never against the camera's motion.
int viewOffset(Core &core, const View &previous, int x, int target) {
  const int moved = x - previous.cameraX;
  const int step = std::max<int>(core.mem_r8s(guest::kCameraLayersAddress + kBoundStep), 0);
  const int viewed = previous.cameraX + previous.offset;
  int view = toward(viewed, x + target, step + std::abs(moved));
  if ((moved > 0 && view < viewed) || (moved < 0 && view > viewed)) {
    view = viewed;
  }
  return view - x;
}

// One side's veil after the frame wants `drawn` of the `reach` columns its view holds past the window. Columns the
// view itself gains or loses are no bar: only a side that stood barred fades in what opens.
SideVeil nextVeil(SideVeil veil, int previousReach, int drawn, int reach) {
  const bool barred = veil.edge < previousReach;
  veil.edge = std::min(veil.edge, reach);
  veil.inner = std::min(veil.inner, reach);
  if (drawn > veil.edge) {
    if (barred && veil.level == 0) {
      veil.inner = veil.edge;
      veil.level = kVeilLevels;
    }
    veil.edge = drawn;
  }
  if (drawn < veil.edge) {
    veil.inner = drawn;
    if (++veil.level >= kVeilLevels) {
      return {drawn, drawn, 0};
    }
    return veil;
  }
  if (veil.level > 0 && --veil.level == 0) {
    veil.inner = veil.edge;
  }
  return veil;
}

} // namespace

View screenView(Core &core) {
  View view;
  if (core.mem_r8(StageWarp::kEngine + StageWarp::kStateOffset) == StageWarp::kFrontEnd &&
      core.mem_r8(StageWarp::kEngine + StageWarp::kSubStateOffset) == StageWarp::kBossPresentation) {
    view.beyond.picture = {0, 0};
  }
  return view;
}

View nextView(Core &core, const View &previous, int margin, const SeenWorld &seen) {
  if (margin <= 0 || core.mem_r8(StageWarp::kEngine + StageWarp::kStateOffset) != StageWarp::kInStage) {
    return screenView(core);
  }
  using Offsets = guest::CameraLayerOffsets;
  const std::uint32_t camera = guest::kCameraLayersAddress;
  const int x = core.mem_r16s(camera + Offsets::kScrollX);
  View view{.cameraX = x, .inStage = true};
  const int minX = core.mem_r16s(camera + Offsets::kBoundMinX);
  const int maxX = core.mem_r16s(camera + Offsets::kBoundMaxX) + camera_layers::kScreenWidth;
  view.room = {std::max(0, x - minX), std::max(0, maxX - camera_layers::kScreenWidth - x)};
  // Past each bound, the world a frame already showed on the window's middle row.
  const int row = core.mem_r16s(camera + Offsets::kScrollY) + camera_layers::kScreenHeight / 2;
  psx::present::HorizontalMargins reach{view.room.left + seen.run(std::min(x, minX), -1, row),
                                        view.room.right +
                                            seen.run(std::max(x + camera_layers::kScreenWidth, maxX), 1, row)};
  // What stands in front of a screen picture is placed on it, so the view ends where the picture does.
  const bool hall = camera_layers::inHallArena(core);
  if (hall) {
    reach = view.room;
  } else if (camera_layers::isScreenPicture(core, 1) || camera_layers::isScreenPicture(core, 2)) {
    reach = {0, 0};
  }
  // A camera that moved further than its follow step (+0x48) in one frame was placed: the view cuts with it.
  const bool follows = previous.inStage && std::abs(x - previous.cameraX) <= core.mem_r8(camera + Offsets::kStepMax);
  // A view past its reach while it moves shows a bar there, which fades in.
  const int target = hall ? camera_layers::hallViewOffset(x) : split(reach, margin);
  view.offset = follows ? viewOffset(core, previous, x, target) : target;
  view.beyond.view = {margin - view.offset, margin + view.offset};
  psx::present::HorizontalMargins &picture = view.beyond.picture;
  picture = reach;
  // A layer that does not loop has no tile left of map column 0 or past its last block. One a stage object places shows
  // pictures from all over its map, so where its map ends says nothing about them.
  for (int layer = 0; layer < static_cast<int>(guest::kCameraLayerCount); ++layer) {
    const std::uint32_t base = camera + static_cast<std::uint32_t>(layer) * guest::kCameraLayerStride;
    if (core.mem_r8(base + Offsets::kEnabled) == 0 || camera_layers::isPlacedByStage(core, layer) ||
        camera_layers::LoopBlocks(core, layer).loops()) {
      continue;
    }
    const int shift = camera_layers::layerShift(core, layer, view.offset, view.beyond.view);
    const int scroll = core.mem_r16s(base + Offsets::kScrollX);
    picture.left = std::min(picture.left, scroll - shift);
    picture.right =
        std::min(picture.right, camera_layers::mapWidth(core, layer) - camera_layers::kScreenWidth - scroll + shift);
  }
  const int left = std::clamp(picture.left, 0, view.beyond.view.left);
  const int right = std::clamp(picture.right, 0, view.beyond.view.right);
  if (follows) {
    view.left = nextVeil(previous.left, previous.beyond.view.left, left, view.beyond.view.left);
    view.right = nextVeil(previous.right, previous.beyond.view.right, right, view.beyond.view.right);
  } else {
    view.left = {left, left, 0};
    view.right = {right, right, 0};
  }
  picture = {view.left.edge, view.right.edge};
  return view;
}

} // namespace x4::view_bounds
