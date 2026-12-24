#include "widescreen_controller.h"

#include "camera_layers.h"
#include "core.h"
#include "debug/stage_warp.h"
#include "draw_info.h"
#include "enhancement_gate.h"
#include "enhancements.h"
#include "game.h"
#include "gp0_primitive_decode.h"
#include "guest_widescreen_projection.h"
#include "ordering_table.h"
#include "runtime/session.h"
#include "view_bounds.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <lucent/log.h>
#include <span>

namespace x4 {
namespace {

// The single SetGeomOffset/SetGeomScreen publication: 320x240, H=512.
constexpr psx::present::GuestProjectionGeometry kRetailProjection{{320, 240}, 320};
constexpr uint32_t kDrawEnvironmentWidthOffset = 4u;

} // namespace

psx::present::PresentationAspect WidescreenPolicy::presentationAspect(const Core &core) const {
  // STR movies are 320x240 pictures without the widened GTE projection, so they stay 4:3 while streaming.
  if (session(core).movieCleanup.ownsPicture()) {
    return psx::present::PresentationAspect::Standard4x3;
  }
  if (!psx::config::enh(widescreenCvar())) {
    return psx::present::PresentationAspect::Standard4x3;
  }
  // The player's Aspect Ratio row (Mods::aspect) picks the widening.
  return psx::present::GuestWidescreenProjection::presentationAspect(core);
}

psx::present::PictureBeyondBuffer WidescreenPolicy::pictureBeyondBuffer(Core &core) const {
  return session(core).widescreen.submittedPicture();
}

WidescreenController::WidescreenController() : WidescreenController(psx::present::latchGuestProjection) {}

WidescreenController::WidescreenController(ProjectionLatch latch) : latch_(latch) {
  if (!latch_) {
    lucent::error("x4-wide", "projection controller requires a plan latch");
    std::abort();
  }
}

void WidescreenController::publishProjection(Core &core, GuestBody retailBody) {
  if (!retailBody) {
    lucent::error("x4-wide", "SetGeomOffset publication requires the retail body");
    std::abort();
  }

  plan_ = latch_(core, kRetailProjection);
  if (plan_.projectionCenterX <= 0 || plan_.guestDrawWidth <= 0 ||
      plan_.guestDrawWidth > std::numeric_limits<uint16_t>::max()) {
    lucent::error("x4-wide",
                  "framework returned an invalid guest projection (center={}, width={})",
                  plan_.projectionCenterX,
                  plan_.guestDrawWidth);
    std::abort();
  }
  projectionPublished_ = true;
  lucent::info("x4-wide",
               "guest projection {}x{} -> {}x{}, OFX={}, draw width={}",
               plan_.nativeProjectionExtent.width,
               plan_.nativeProjectionExtent.height,
               plan_.projectionExtent.width,
               plan_.projectionExtent.height,
               plan_.projectionCenterX,
               plan_.guestDrawWidth);

  // Only OFX comes from the plan (retail on the record path); OFY (a1) and H stay retail.
  core.r[4] = static_cast<uint32_t>(plan_.projectionCenterX);
  retailBody(&core);
}

void WidescreenController::publishDrawEnvironment(Core &core, GuestBody retailBody) {
  if (!retailBody) {
    lucent::error("x4-wide", "SetDefDrawEnv publication requires the retail body");
    std::abort();
  }
  if (!projectionPublished_) {
    lucent::error("x4-wide",
                  "SetDefDrawEnv ran before SLUS_005.61 published its measured projection; refusing "
                  "an unpaired guest clip");
    std::abort();
  }

  const uint32_t environment = core.r[4];
  retailBody(&core);

  // Only RECT.w is replaced; the retail body owns every other field.
  core.mem_w16(environment + kDrawEnvironmentWidthOffset, static_cast<uint16_t>(plan_.guestDrawWidth));
}

psx::present::RecordWindows WidescreenController::windows(Core &core) const {
  if (!plan_.widescreen()) {
    return {};
  }
  return psx::present::fitWindows(pictured(core).beyond, plan_.presentationHorizontalMargin);
}

psx::present::HorizontalMargins WidescreenController::roomMargins(Core &core) const {
  const psx::present::HorizontalMargins drawn = windows(core).drawn;
  const psx::present::HorizontalMargins room = pictured(core).room;
  return {std::min(drawn.left, room.left), std::min(drawn.right, room.right)};
}

psx::present::HorizontalMargins WidescreenController::clearMargins(Core &core) const {
  const psx::present::HorizontalMargins drawn = windows(core).drawn;
  const psx::present::HorizontalMargins clear = pictured(core).clear();
  return {std::min(drawn.left, clear.left), std::min(drawn.right, clear.right)};
}

psx::present::HorizontalMargins WidescreenController::gaugeMargins(Core &core) const {
  const psx::present::HorizontalMargins clear = clearMargins(core);
  const psx::present::HorizontalMargins gauges = psx::present::hudMargins(core, psx::present::HudRow::Top);
  return {std::min(clear.left, gauges.left), std::min(clear.right, gauges.right)};
}

void WidescreenController::veilBars(Core &core, std::uint32_t root) const {
  const view_bounds::View view = pictured(core);
  if (!plan_.widescreen() || (view.left.level == 0 && view.right.level == 0)) {
    return;
  }
  // The table's last packet, so the veil is drawn over everything, the HUD included (it stands inside clearMargins).
  std::uint32_t last = root;
  for (std::uint32_t next = core.mem_r32(last) & psx::gpu::kOtNextAddressMask; next != psx::gpu::kOtNextAddressMask;
       next = core.mem_r32(last) & psx::gpu::kOtNextAddressMask) {
    last = psx::gpu::guestAddressOf(next);
  }
  // GP0(E1h) semi-transparency 2 (B - F), then a semi-transparent monochrome rectangle (GP0 62h) per veiled strip:
  // a level of n subtracts n from every 5-bit channel.
  constexpr std::uint32_t kSubtractMode = 0xE1000000u | (2u << 5) | (1u << 10);
  constexpr std::uint32_t kVeilRectangle = 0x62000000u;
  constexpr int kHeight = kRetailProjection.extent.height;
  const auto strip = [&](int x0, int x1, int level) {
    if (x1 <= x0 || level <= 0) {
      return;
    }
    const std::uint32_t grey = static_cast<std::uint32_t>(level) << 3;
    const std::array<std::uint32_t, 4> words{kSubtractMode,
                                             kVeilRectangle | grey << 16 | grey << 8 | grey,
                                             static_cast<std::uint32_t>(x0) & 0xFFFFu,
                                             static_cast<std::uint32_t>(kHeight) << 16 |
                                                 static_cast<std::uint32_t>(x1 - x0)};
    const psx::gpu::PacketBuffer<4> packet{std::span<const std::uint32_t, 4>(words)};
    core.hostPackets.insertAfter(core, root, last, packet.view(), draw_info::kDrawOTag);
  };
  const psx::present::HorizontalMargins drawn = windows(core).drawn;
  const psx::present::HorizontalMargins clear = clearMargins(core);
  strip(-drawn.left, -clear.left, view.left.level);
  strip(kRetailProjection.extent.width + clear.right, kRetailProjection.extent.width + drawn.right, view.right.level);
}

void WidescreenController::stepView(Core &core) {
  const int margin = plan_.widescreen() ? plan_.presentationHorizontalMargin : 0;
  if (core.mem_r8(StageWarp::kEngine + StageWarp::kStateOffset) == StageWarp::kInStage) {
    seen_.follow(core);
  } else {
    seen_.forget();
  }
  view_ = view_bounds::nextView(core, view_, margin, seen_);
  if (view_.inStage) {
    const psx::present::HorizontalMargins clear = view_.clear();
    const int y = core.mem_r16s(guest::kCameraLayersAddress + guest::CameraLayerOffsets::kScrollY);
    seen_.mark(view_.cameraX - clear.left,
               view_.cameraX + camera_layers::kScreenWidth + clear.right,
               y,
               y + camera_layers::kScreenHeight);
  }
  lucent::debug("x4-view",
                "camera {} offset {} view {}|{} picture {}|{} veil {}@{}|{}@{}",
                view_.cameraX,
                view_.offset,
                view_.beyond.view.left,
                view_.beyond.view.right,
                view_.beyond.picture.left,
                view_.beyond.picture.right,
                view_.left.inner,
                view_.left.level,
                view_.right.inner,
                view_.right.level);
}

namespace {

void writeMargins(psx::platform::BlobWriter &out, const psx::present::HorizontalMargins &margins) {
  out.i32(margins.left);
  out.i32(margins.right);
}

psx::present::HorizontalMargins readMargins(psx::platform::BlobReader &in) {
  const int left = in.i32();
  const int right = in.i32();
  return {left, right};
}

void writeBeyond(psx::platform::BlobWriter &out, const psx::present::PictureBeyondBuffer &beyond) {
  writeMargins(out, beyond.view);
  writeMargins(out, beyond.picture);
}

psx::present::PictureBeyondBuffer readBeyond(psx::platform::BlobReader &in) {
  const psx::present::HorizontalMargins view = readMargins(in);
  return {.view = view, .picture = readMargins(in)};
}

void writeVeil(psx::platform::BlobWriter &out, const view_bounds::SideVeil &veil) {
  out.i32(veil.edge);
  out.i32(veil.inner);
  out.i32(veil.level);
}

view_bounds::SideVeil readVeil(psx::platform::BlobReader &in) {
  const int edge = in.i32();
  const int inner = in.i32();
  return {.edge = edge, .inner = inner, .level = in.i32()};
}

} // namespace

void WidescreenController::saveView(psx::platform::BlobWriter &out) const {
  out.i32(view_.offset);
  writeBeyond(out, view_.beyond);
  out.i32(view_.cameraX);
  out.boolean(view_.inStage);
  writeMargins(out, view_.room);
  writeVeil(out, view_.left);
  writeVeil(out, view_.right);
  writeBeyond(out, submitted_);
  seen_.save(out);
}

bool WidescreenController::loadView(psx::platform::BlobReader &in, bool withReach, std::string &error) {
  view_bounds::View view;
  view.offset = in.i32();
  view.beyond = readBeyond(in);
  view.cameraX = in.i32();
  view.inStage = in.boolean();
  if (withReach) {
    view.room = readMargins(in);
    view.left = readVeil(in);
    view.right = readVeil(in);
  } else {
    view.inStage = false;
  }
  const psx::present::PictureBeyondBuffer submitted = readBeyond(in);
  if (withReach && !seen_.load(in, error)) {
    return false;
  }
  if (!in.ok()) {
    error = "x4 view: the stream ends early";
    return false;
  }
  if (!withReach) {
    seen_.forget();
  }
  view_ = view;
  submitted_ = submitted;
  return true;
}

camera_layers::LayerShifts WidescreenController::layerShifts(Core &core) const {
  const view_bounds::View view = pictured(core);
  return camera_layers::layerShifts(core, view.offset, view.beyond.view);
}

view_bounds::View WidescreenController::pictured(Core &core) const {
  if (core.mem_r8(StageWarp::kEngine + StageWarp::kStateOffset) != StageWarp::kInStage) {
    return view_bounds::screenView(core);
  }
  if (core.mem_r8(StageWarp::kEngine + StageWarp::kSubStateOffset) != StageWarp::kPauseMenu) {
    return view_;
  }
  // Opening (state 0): the stage fades out through steps 0 and 1 (0x8002FD28, 0x8002FD70), then the menu fades in.
  // Closing (state 2): the menu fades out, then the stage fades in from step 3 (0x80031130).
  constexpr std::uint8_t kOpening = 0;
  constexpr std::uint8_t kOpeningStageSteps = 2;
  constexpr std::uint8_t kClosing = 2;
  constexpr std::uint8_t kClosingStageStep = 3;
  const std::uint8_t state = core.mem_r8(StageWarp::kPauseObject + 4u);
  const std::uint8_t step = core.mem_r8(StageWarp::kPauseObject + 5u);
  const bool stage =
      (state == kOpening && step < kOpeningStageSteps) || (state == kClosing && step == kClosingStageStep);
  return stage ? view_ : view_bounds::screenView(core);
}

void WidescreenController::submitFrame(Core &core) {
  // Outside a stage no camera layer runs, so the view returns to the camera here.
  if (core.mem_r8(StageWarp::kEngine + StageWarp::kStateOffset) != StageWarp::kInStage) {
    view_ = view_bounds::screenView(core);
  }
  submitted_ = pictured(core).beyond;
}

void WidescreenController::synchronizePresentation(Core &core) {
  if (!projectionPublished_) {
    lucent::error("x4-wide", "frame presentation ran before the title published its projection");
    std::abort();
  }

  // Re-latch so the cull margin follows the policy: 4:3 during movies, wide again after.
  plan_ = latch_(core, kRetailProjection);
}

} // namespace x4
