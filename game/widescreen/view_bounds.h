// view_bounds.h - the host view camera: where the wide view stands against the gameplay camera's bounds.
#pragma once

#include "guest_widescreen_projection.h"
#include "seen_world.h"

class Core;

namespace x4::view_bounds {

// One side's picture edge: `edge` columns past the 4:3 window are drawn, and those past `inner` are veiled by a
// shade `level` steps dark (kVeilLevels is black). A bar fades in by darkening its columns before they stop being
// drawn, and fades out by drawing them dark and lightening them.
struct SideVeil {
  int edge = 0;
  int inner = 0;
  int level = 0;

  bool operator==(const SideVeil &) const = default;
};

// One 5-bit colour level per frame, the finest step the GPU draws.
inline constexpr int kVeilLevels = 31;

// The view for one frame: the 4:3 window sits `offset` columns right of the guest camera inside the wide view, which
// reaches `beyond.view` past the window each side and holds `beyond.picture` of it (psx::present::fitWindows).
struct View {
  int offset = 0;
  psx::present::PictureBeyondBuffer beyond;
  int cameraX = 0;
  bool inStage = false;
  // Columns each side of the window inside the camera's bounds.
  psx::present::HorizontalMargins room;
  SideVeil left;
  SideVeil right;

  // Columns past the window each side that are drawn and not veiled.
  psx::present::HorizontalMargins clear() const {
    return {left.level > 0 ? left.inner : left.edge, right.level > 0 ? right.inner : right.edge};
  }
};

// The view outside a stage, where no camera bound runs: the whole widening, except on the boss presentation, a 4:3
// card whose map beside the window holds other screens' art, so its picture is the window.
View screenView(Core &core);

// The view after the camera layers moved this frame. It reaches as far as layer 0's clamp window (FUN_80028BF0, moved
// by FUN_80028690) and, past each bound, the world `seen` already showed; it moves toward the split nearest the
// window's centre at most +0x47 columns per frame beyond the camera's own motion, and never against it, so a bound
// that jumps never jumps the view. A view wider than its reach keeps the window as near its centre as it fits. A
// layer whose map ends inside the view narrows the picture, which is pillarboxed in place; a bar that opens or closes
// fades (SideVeil).
View nextView(Core &core, const View &previous, int margin, const SeenWorld &seen);

} // namespace x4::view_bounds
