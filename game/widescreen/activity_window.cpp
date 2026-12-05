// SPDX-License-Identifier: AGPL-3.0-or-later
// activity_window.cpp - the SLUS_005.61 placement scans and lifetime checks, widened by the presentation margin.
#include "activity_window.h"

#include "core.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"
#include "runtime/session.h"
#include "visibility_cull.h"

#include <algorithm>

namespace x4::activity {
namespace {

constexpr int kArg0 = 4;
constexpr int kArg1 = 5;
constexpr int kArg2 = 6;
constexpr int kArg3 = 7;
constexpr int kReturnValue = 2;
constexpr int kStackPointer = 29;
constexpr int kReturnAddress = 31;
// The caller's frame: the four argument slots, then the fifth argument at sp+16 (`lw 0x10(sp)` in 0x80028FEC).
constexpr std::uint32_t kCallFrameBytes = 24u;
constexpr std::uint32_t kFifthArgument = 16u;

// The retail boxes are passed as s16 (`sll 16; sra 16` before each `jal 0x80028FEC`).
std::uint32_t guestShort(int value) {
  return static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(value)));
}

int readShort(Core &core, std::uint32_t address) {
  return static_cast<std::int16_t>(core.mem_r16(address));
}

psx::present::HorizontalMargins presentedMargins(Core &core) {
  return session(core).widescreen.windows(core).drawn;
}

void placeInBox(Core &core, const Box &box, std::uint32_t link) {
  core.r[kStackPointer] -= kCallFrameBytes;
  core.mem_w32(core.r[kStackPointer] + kFifthArgument, static_cast<std::uint32_t>(box.direction));
  core.r[kArg0] = guestShort(box.left);
  core.r[kArg1] = guestShort(box.right);
  core.r[kArg2] = guestShort(box.top);
  core.r[kArg3] = guestShort(box.bottom);
  core.r[kReturnAddress] = link;
  psx::cpu::callGuestToReturnResuming(core, "activity::placeInBox", kPlaceInBox, link);
  core.r[kStackPointer] += kCallFrameBytes;
}

void stripScan(Core *core) {
  const std::uint32_t link = core->r[kReturnAddress];
  ScannedMargins &scanned = session(*core).scannedMargins;
  const psx::present::HorizontalMargins margins = presentedMargins(*core);
  const StripBoxes boxes = stripBoxes({.cameraX = readShort(*core, kCameraX),
                                       .cameraY = readShort(*core, kCameraY),
                                       .scannedX = readShort(*core, kScannedX),
                                       .scannedY = readShort(*core, kScannedY),
                                       .scannedMargins = scanned.get()},
                                      margins);
  if (boxes.right) {
    placeInBox(*core, boxes.rightColumns, link);
  }
  if (boxes.left) {
    placeInBox(*core, boxes.leftColumns, link);
  }
  if (boxes.vertical) {
    placeInBox(*core, boxes.rows, link);
  }
  scanned.set(margins);
  core->r[kReturnAddress] = link;
}

void viewScan(Core *core) {
  const std::uint32_t link = core->r[kReturnAddress];
  const psx::present::HorizontalMargins margins = presentedMargins(*core);
  placeInBox(*core, viewBox(readShort(*core, kCameraX), readShort(*core, kCameraY), margins), link);
  session(*core).scannedMargins.set(margins);
  const std::uint32_t entry =
      kStageGroupTable +
      (core->mem_r8(kStage) * 2u + static_cast<std::uint32_t>(static_cast<std::int8_t>(core->mem_r8(kStagePart)))) * 4u;
  core->r[kArg0] = core->mem_r32(entry);
  core->r[kReturnAddress] = link;
  psx::cpu::callGuestToReturnResuming(*core, "activity::placeStageGroup", kPlaceStageGroup, link);
  core->r[kReturnAddress] = link;
}

void publishOutside(Core &core, bool inside) {
  core.r[kReturnValue] = inside ? 0u : 1u;
}

bool insideLifetime(Core &core, std::uint32_t object, const cull::Slack &slack) {
  const cull::VisibilityCull window = cull::presentedCull(core);
  const cull::ScreenCoordinate x = window.screenX(core, object, cull::ObjectLayout::BaseObject);
  const cull::ScreenCoordinate y = window.screenY(core, object, cull::ObjectLayout::BaseObject);
  return window.inside(x.value, y.value, slack.halfWidth, slack.halfHeight);
}

void outsideLoose(Core *core) {
  publishOutside(*core, insideLifetime(*core, core->r[kArg0], {kLifetimeSlack, kLifetimeSlack}));
}

// a1/a2 are s16 half-extents (`sll 16; sra 16` at entry).
void outsideParametric(Core *core) {
  publishOutside(
      *core,
      insideLifetime(*core,
                     core->r[kArg0],
                     {static_cast<std::int16_t>(core->r[kArg1]), static_cast<std::int16_t>(core->r[kArg2])}));
}

void outsideLooseLayer0(Core *core) {
  const std::uint32_t object = core->r[kArg0];
  const int x = static_cast<std::int16_t>(core->mem_r16(object + cull::kPositionIntegerX) - core->mem_r16(kCameraX));
  const int y = static_cast<std::int16_t>(core->mem_r16(object + cull::kPositionIntegerY) - core->mem_r16(kCameraY));
  const cull::VisibilityCull window = cull::presentedCull(*core);
  publishOutside(*core, window.inside(x, y, kLifetimeSlack, kLifetimeSlack));
}

} // namespace

StripBoxes stripBoxes(const ScanStep &step, psx::present::HorizontalMargins margins) {
  const auto [cameraX, cameraY, scannedX, scannedY, scannedMargins] = step;
  StripBoxes boxes;
  const int leftEdge = cameraX + RetailBox::kLeft - margins.left;
  const int rightEdge = cameraX + RetailBox::kRight + margins.right;
  const int top = cameraY + RetailBox::kTop;
  const int bottom = cameraY + RetailBox::kBottom;
  // The last scan placed strictly inside its edges; the boxes are open too, so each opens one column before them.
  const int scannedRight = scannedX + RetailBox::kRight + scannedMargins.right;
  const int scannedLeft = scannedX + RetailBox::kLeft - scannedMargins.left;
  if (scannedX < cameraX || margins.right > scannedMargins.right) {
    const int opened = scannedRight - 1;
    boxes.right = true;
    boxes.rightColumns = {scannedX < cameraX ? std::min(opened, rightEdge - RetailBox::kStrip) : opened,
                          rightEdge,
                          top,
                          bottom,
                          Direction::Right};
  }
  if (scannedX > cameraX || margins.left > scannedMargins.left) {
    const int opened = scannedLeft + 1;
    boxes.left = true;
    boxes.leftColumns = {leftEdge,
                         scannedX > cameraX ? std::max(opened, leftEdge + RetailBox::kStrip) : opened,
                         top,
                         bottom,
                         Direction::Left};
  }
  if (scannedY != cameraY) {
    const bool down = scannedY < cameraY;
    boxes.vertical = true;
    boxes.rows = {leftEdge,
                  rightEdge,
                  down ? cameraY + RetailBox::kDownStripTop : top,
                  down ? bottom : cameraY + RetailBox::kUpStripBottom,
                  down ? Direction::Down : Direction::Up};
  }
  return boxes;
}

Box viewBox(int cameraX, int cameraY, psx::present::HorizontalMargins margins) {
  return {cameraX + RetailBox::kLeft - margins.left,
          cameraX + RetailBox::kRight + margins.right,
          cameraY + RetailBox::kTop,
          cameraY + RetailBox::kBottom,
          Direction::Whole};
}

void ScannedMargins::save(psx::platform::BlobWriter &out) const {
  out.i32(margins_.left);
  out.i32(margins_.right);
}

bool ScannedMargins::load(psx::platform::BlobReader &in, std::string &error) {
  const int left = in.i32();
  const int right = in.i32();
  if (!in.ok()) {
    error = "x4 scanned margins: the stream ends early";
    return false;
  }
  margins_ = {left, right};
  return true;
}

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kStripScan, "activity::stripScan", stripScan);
  psx::cpu::installNativeOverride(core, kViewScan, "activity::viewScan", viewScan);
  psx::cpu::installNativeOverride(core, kOutsideLoose, "activity::outsideLoose", outsideLoose);
  psx::cpu::installNativeOverride(core, kOutsideParametric, "activity::outsideParametric", outsideParametric);
  psx::cpu::installNativeOverride(core, kOutsideLooseLayer0, "activity::outsideLooseLayer0", outsideLooseLayer0);
}

} // namespace x4::activity
