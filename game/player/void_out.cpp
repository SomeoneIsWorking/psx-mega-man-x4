// SPDX-License-Identifier: AGPL-3.0-or-later
#include "player/void_out.h"

#include "core.h"
#include "enhancements.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "player_object.h"
#include "resumable_guest_call.h"
#include "runtime/session.h"
#include "stage_warp.h"

#include <algorithm>
#include <cstdlib>
#include <lucent/log.h>

namespace x4::void_out {
namespace {

constexpr int kArg0 = 4;

constexpr std::uint32_t kCheckDamage = 0x80033BC8u;
// The routines that write a life of 0x80, "killed", without going through damage.
constexpr std::uint32_t kClampCamera = 0x80027BE4u;  // the camera's bounds: the player fell below the lowest one
constexpr std::uint32_t kCrusherWall = 0x800C3438u;  // the moving wall over a player who stands
constexpr std::uint32_t kArmorBounds = 0x800402C4u;  // the ride armor fell below the lowest bound
constexpr std::uint32_t kChaserBounds = 0x8003D01Cu; // the chaser is pressed off the screen's left edge
// What the retail hit does to the body (0x80033D54), and the standing state it can go back to.
constexpr std::uint32_t kSetBox = 0x80035EA4u;
constexpr std::uint32_t kResetActions = 0x80033D10u;
constexpr std::uint32_t kEnterIdle = 0x800343A4u;
constexpr std::uint32_t kPlaySound = 0x8001540Cu;
constexpr std::uint32_t kVoices = 3u; // sounds 0 and 1: hurt

// Body fields the players and vehicles share.
constexpr std::uint32_t kState = 0x04u;
constexpr std::uint32_t kSubState = 0x05u;
constexpr std::uint32_t kStep = 0x06u;
constexpr std::uint32_t kXPos = 0x08u;
constexpr std::uint32_t kXPixels = 0x0Au;
constexpr std::uint32_t kYPos = 0x0Cu;
constexpr std::uint32_t kYPixels = 0x0Eu;
constexpr std::uint32_t kPreviousXPos = 0x18u;
constexpr std::uint32_t kPreviousYPos = 0x1Cu;
constexpr std::uint32_t kVelocityX = 0x20u;
constexpr std::uint32_t kVelocityY = 0x24u;
constexpr std::uint32_t kAccelerationX = 0x28u;
constexpr std::uint32_t kGravity = 0x2Cu;
constexpr std::uint32_t kLife = 0x5Cu; // low seven bits; bit 7 a hit this frame
constexpr std::uint32_t kInvincible = 0x61u;
constexpr std::uint32_t kAirState = 0x67u;
constexpr std::uint32_t kTerrainContact = 0x70u;
constexpr std::uint32_t kObjectContact = 0x71u;
constexpr std::uint32_t kTouchesSpikes = 0x79u;
constexpr std::uint32_t kSpikeImmune = 0x7Au;
constexpr std::uint32_t kContact = 0x89u;   // terrain and object contact, this frame's
constexpr std::uint32_t kHurtPhase = 0xA4u; // negative: blinking
constexpr std::uint32_t kScriptState = 0xC0u;
constexpr std::uint32_t kInputLocked = 0xC3u;
constexpr std::uint32_t kCapsuleState = 0xC4u;
constexpr std::uint32_t kRideState = 0xC5u; // negative while riding
constexpr std::uint32_t kIsClone = 0xD9u;
constexpr std::uint32_t kNovaStrike = 0xE0u;
constexpr std::uint8_t kLifeMask = 0x7Fu;
constexpr std::uint8_t kKilled = 0x80u;
constexpr std::uint8_t kSides = 0x03u;
constexpr std::uint8_t kCeilingAndGround = 0x0Cu;
constexpr std::uint8_t kGround = 0x08u;
constexpr std::uint8_t kInControl = 1u;
constexpr std::uint8_t kBeamIn = 0u;
constexpr std::uint8_t kBeamOut = 1u;
constexpr std::uint8_t kFirstStanding = 2u; // idle, walk's start, walk, settle
constexpr std::uint8_t kLastStanding = 5u;

// The ride armor or the chaser.
constexpr std::uint32_t kVehicle = 0x80173A30u;
constexpr std::uint8_t kArmorId = 1u;
constexpr std::uint32_t kArmorFlags = 0x97u;
constexpr std::uint8_t kArmorOccupied = 0x40u;
constexpr std::uint8_t kRidden = 1u; // state
constexpr std::uint8_t kChaserFalling = 4u;

constexpr std::uint8_t kFromCheckpoint = 0xFFu; // stage end -1: again from the checkpoint, life and weapons kept
constexpr std::uint8_t kLocked = 1u;

constexpr std::uint32_t kCamera = guest::kCameraLayersAddress;
using Layer = guest::CameraLayerOffsets;
constexpr int kViewWidth = 320;
constexpr int kViewHeight = 240;
// The dead zone the camera keeps the player in (0x80027908).
constexpr int kFollowX = 0xA0;
constexpr int kFollowTop = 0x60;
constexpr int kFollowBottom = 0xC0;

constexpr std::uint8_t kCost = 8; // of a full gauge of 32
constexpr std::uint8_t kSafeFrames = 0x78u;
constexpr int kSettled = 240;
constexpr std::size_t kPlaces = 16;
constexpr int kStride = 48;
constexpr int kCrushDistance = 64;
constexpr int kPanFrames = 90;
constexpr std::uint8_t kPanStep = 16; // under the 32 pixels of an object strip, so none is skipped
constexpr int kHoldFrames = 180;
constexpr int kChaserX = 0x60;
constexpr int kChaserY = 0x40;
constexpr int kChaserReach = 0x60;

const char *name(Cause cause) {
  switch (cause) {
  case Cause::Pit:
    return "a pit";
  case Cause::Spikes:
    return "spikes";
  case Cause::Crushed:
    return "crushed";
  case Cause::Wall:
    return "a moving wall";
  case Cause::Edge:
    return "the screen's edge";
  case Cause::None:
    break;
  }
  return "nothing";
}

WorldPoint position(Core &core, std::uint32_t object) {
  return {.x = core.mem_r16s(object + kXPixels), .y = core.mem_r16s(object + kYPixels)};
}

// Moves an object at once: no travel for the terrain test, and at rest.
void place(Core &core, std::uint32_t object, WorldPoint point) {
  const std::uint32_t x = static_cast<std::uint32_t>(point.x) << 16;
  const std::uint32_t y = static_cast<std::uint32_t>(point.y) << 16;
  core.mem_w32(object + kXPos, x);
  core.mem_w32(object + kPreviousXPos, x);
  core.mem_w32(object + kYPos, y);
  core.mem_w32(object + kPreviousYPos, y);
  for (const std::uint32_t speed : {kVelocityX, kVelocityY, kAccelerationX, kGravity}) {
    core.mem_w32(object + speed, 0);
  }
}

bool near(WorldPoint a, WorldPoint b, int distance) {
  return std::abs(a.x - b.x) < distance && std::abs(a.y - b.y) < distance;
}

bool riding(Core &core, std::uint32_t body) {
  return static_cast<std::int8_t>(core.mem_r8(body + kRideState)) < 0;
}

bool inArmor(Core &core, std::uint32_t body) {
  return riding(core, body) && core.mem_r8(kVehicle + guest::PlayerOffsets::kId) == kArmorId;
}

struct CameraBounds {
  int minX, maxX, minY, maxY;
};

CameraBounds bounds(Core &core) {
  return {.minX = core.mem_r16s(kCamera + Layer::kBoundMinX),
          .maxX = core.mem_r16s(kCamera + Layer::kBoundMaxX),
          .minY = core.mem_r16s(kCamera + Layer::kBoundMinY),
          .maxY = core.mem_r16s(kCamera + Layer::kBoundMaxY)};
}

bool on() {
  return enhancementOn(voidOutCvar());
}

} // namespace

void SafeGround::remember(WorldPoint point) {
  if (!places_.empty() && near(places_.back(), point, kStride)) {
    return;
  }
  drop(point);
  if (places_.size() == kPlaces) {
    places_.erase(places_.begin());
  }
  places_.push_back(point);
}

void SafeGround::drop(WorldPoint point) {
  std::erase_if(places_, [point](WorldPoint known) {
    return near(known, point, kStride);
  });
}

VoidOut::Seat &VoidOut::seat(Core &core) {
  return seats_[session(core).coop.projected() ? 1 : 0];
}

Cause VoidOut::causeOf(Core &core, Seat &seat, std::uint32_t body) const {
  if (seat.pending != Cause::None) {
    return seat.pending;
  }
  const std::uint8_t contact = core.mem_r8(body + kContact);
  if ((contact & kCeilingAndGround) == kCeilingAndGround || (contact & kSides) == kSides) {
    return Cause::Crushed;
  }
  const bool exposed = core.mem_r8(body + kInvincible) == 0 && core.mem_r8(body + kSpikeImmune) == 0;
  return exposed && core.mem_r8(body + kTouchesSpikes) != 0 ? Cause::Spikes : Cause::None;
}

void VoidOut::remember(Core &core, Seat &seat, std::uint32_t body) {
  if (core.mem_r8(body + kState) != kInControl || core.mem_r8(body + kScriptState) != 0 ||
      core.mem_r8(body + kCapsuleState) != 0) {
    return;
  }
  const bool armor = inArmor(core, body);
  const std::uint8_t subState = core.mem_r8(body + kSubState);
  if (!armor && (core.mem_r8(body + kRideState) != 0 || subState < kFirstStanding || subState > kLastStanding)) {
    return;
  }
  const std::uint32_t object = armor ? kVehicle : body;
  // On rock, and not on something that moves.
  if ((core.mem_r8(object + kTerrainContact) & kGround) == 0 || (core.mem_r8(object + kObjectContact) & kGround) != 0) {
    return;
  }
  const WorldPoint point = position(core, object);
  if (Terrain(core).standable(point, TerrainBox::of(core, object))) {
    (armor ? seat.armorGround : seat.ground).remember(point);
  }
}

std::optional<WorldPoint>
VoidOut::choose(Core &core, Seat &seat, SafeGround &ground, std::uint32_t object, Cause cause) const {
  // The place that did not help a moment ago will not help now.
  if (seat.sinceVoid < kSettled) {
    ground.drop(seat.lastPlace);
  }
  const Terrain terrain(core);
  const TerrainBox box = TerrainBox::of(core, object);
  const WorldPoint here = position(core, object);
  const CameraBounds limits = bounds(core);
  const bool playerTwo = session(core).coop.projected();
  const int cameraX = core.mem_r16s(kCamera + Layer::kScrollX);
  const int cameraY = core.mem_r16s(kCamera + Layer::kScrollY);
  const std::vector<WorldPoint> &places = ground.places();
  for (auto known = places.rbegin(); known != places.rend(); ++known) {
    const int left = playerTwo ? cameraX : limits.minX;
    const int right = (playerTwo ? cameraX : limits.maxX) + kViewWidth;
    const int top = playerTwo ? cameraY : limits.minY;
    const int bottom = (playerTwo ? cameraY : limits.maxY) + kViewHeight;
    const bool reachable =
        known->x >= left + kStride / 2 && known->x < right - kStride / 2 && known->y >= top && known->y < bottom;
    const bool crushedThere = cause == Cause::Crushed && near(*known, here, kCrushDistance);
    if (reachable && !crushedThere && terrain.standable(*known, box)) {
      return *known;
    }
  }
  return inView(core, object, cause);
}

std::optional<WorldPoint> VoidOut::inView(Core &core, std::uint32_t object, Cause cause) const {
  constexpr int kMargin = 32;
  constexpr int kTile = 16;
  const Terrain terrain(core);
  const TerrainBox box = TerrainBox::of(core, object);
  const WorldPoint here = position(core, object);
  const int cameraX = core.mem_r16s(kCamera + Layer::kScrollX);
  const int cameraY = core.mem_r16s(kCamera + Layer::kScrollY);
  std::optional<WorldPoint> best;
  int bestDistance = 0;
  for (int feet = (cameraY + 2 * kMargin) / kTile * kTile; feet < cameraY + kViewHeight - kTile; feet += kTile) {
    for (int x = cameraX + kMargin; x <= cameraX + kViewWidth - kMargin; x += kTile) {
      const WorldPoint point{.x = x, .y = feet - box.offsetY - box.halfHeight};
      const int distance = std::abs(point.x - here.x) + std::abs(point.y - here.y);
      if ((best && distance >= bestDistance) || !terrain.standable(point, box) ||
          (cause == Cause::Crushed && near(point, here, kCrushDistance))) {
        continue;
      }
      best = point;
      bestDistance = distance;
    }
  }
  return best;
}

void VoidOut::standAt(Core &core, std::uint32_t body, WorldPoint point, std::uint8_t life) {
  const std::uint32_t link = core.r[31];
  psx::cpu::callGuestNow(core, "void_out::standAt", kSetBox, body);
  psx::cpu::callGuestNow(core, "void_out::standAt", kResetActions, body);
  place(core, body, point);
  core.mem_w8(body + kLife, life);
  core.mem_w8(body + kInvincible, kSafeFrames);
  core.mem_w8(body + kHurtPhase, 0xFFu);
  core.mem_w8(body + kAirState, 0);
  core.mem_w8(body + kTouchesSpikes, 0);
  core.mem_w8(body + kNovaStrike, 0);
  if (core.mem_r8(body + kScriptState) == 0) {
    core.mem_w8(body + kSpikeImmune, 0);
  }
  core.mem_w8(body + kTerrainContact, kGround);
  core.mem_w8(body + kObjectContact, 0);
  core.mem_w8(body + kContact, kGround);
  psx::cpu::callGuestNow(core, "void_out::standAt", kEnterIdle, body);
  core.r[31] = link;
}

// The stage's own way of going on in another part of it (0x800200D4): fades, sets the stage up at the checkpoint, and
// keeps the life and the weapons.
void VoidOut::toCheckpoint(Core &core, std::uint32_t body, std::uint8_t life) {
  core.mem_w8(body + kLife, life);
  core.mem_w8(body + kState, StageWarp::kPhaseStageEnd);
  core.mem_w8(StageWarp::kEngine + StageWarp::kStageEndOffset, kFromCheckpoint);
  core.mem_w8(StageWarp::kEngine + StageWarp::kStageIntroOffset, kLocked);
}

bool VoidOut::putBack(Core &core, Seat &seat, std::uint32_t body, Cause cause, std::uint8_t life) {
  const bool playerTwo = session(core).coop.projected();
  const WorldPoint from = position(core, body);
  if (riding(core, body) && !inArmor(core, body)) {
    core.mem_w8(body + kLife, life);
    core.mem_w8(kVehicle + kLife, life | kKilled); // a hit that leaves `life`: the chaser blinks and cannot be hit
    chaserHold_ = kHoldFrames;
    lucent::info("x4-void", "{} at {},{}: life {}, the chaser is put back in view", name(cause), from.x, from.y, life);
    return true;
  }
  const bool armor = inArmor(core, body);
  const std::uint32_t object = armor ? kVehicle : body;
  if (!armor) {
    const std::uint32_t link = core.r[31];
    psx::cpu::callGuestNow(core, "void_out::putBack", kSetBox, body);
    core.r[31] = link;
  }
  const std::optional<WorldPoint> found = choose(core, seat, armor ? seat.armorGround : seat.ground, object, cause);
  if (!found) {
    if (playerTwo) {
      return false;
    }
    lucent::info("x4-void", "{} at {},{}: life {}, back to the checkpoint", name(cause), from.x, from.y, life);
    toCheckpoint(core, body, life);
    return true;
  }
  seat.lastPlace = *found;
  if (armor) {
    place(core, kVehicle, *found);
    place(core, body, *found);
    core.mem_w8(body + kLife, life);
  } else {
    standAt(core, body, *found, life);
  }
  const std::uint32_t link = core.r[31];
  psx::cpu::callGuestNow(core, "void_out::putBack", kPlaySound, kVoices, static_cast<std::uint32_t>(from.x & 1), body);
  core.r[31] = link;
  if (!playerTwo) {
    startPan(core);
  }
  lucent::info("x4-void", "{} at {},{}: life {}, back at {},{}", name(cause), from.x, from.y, life, found->x, found->y);
  return true;
}

void VoidOut::startPan(Core &core) {
  if (pan_.frames == 0) {
    pan_.step = core.mem_r8(kCamera + Layer::kStepMax);
  }
  pan_.frames = kPanFrames;
}

void VoidOut::pan(Core &core, std::uint32_t body) {
  if (pan_.frames == 0) {
    return;
  }
  const CameraBounds limits = bounds(core);
  const WorldPoint point = position(core, body);
  const int cameraX = core.mem_r16s(kCamera + Layer::kScrollX);
  const int cameraY = core.mem_r16s(kCamera + Layer::kScrollY);
  const auto within = [](int value, int low, int high) {
    return std::max(low, std::min(value, high));
  };
  const bool acrossDone = std::abs(within(point.x - kFollowX, limits.minX, limits.maxX) - cameraX) <= kPanStep;
  const int downward = point.y - cameraY;
  const bool upDone =
      (downward >= kFollowTop || cameraY <= limits.minY) && (downward <= kFollowBottom || cameraY >= limits.maxY);
  --pan_.frames;
  if ((acrossDone && upDone) || pan_.frames == 0) {
    pan_.frames = 0;
    core.mem_w8(kCamera + Layer::kStepMax, pan_.step);
    return;
  }
  core.mem_w8(kCamera + Layer::kStepMax, kPanStep);
  core.mem_w8(body + kInvincible, kSafeFrames);
  core.mem_w8(body + kInputLocked, kLocked);
}

// The section scrolls on, so there is no ground to go back to: the chaser hangs in view until the road is under it.
void VoidOut::holdChaser(Core &core, std::uint32_t body) {
  if (chaserHold_ == 0) {
    return;
  }
  const Terrain terrain(core);
  const TerrainBox box = TerrainBox::of(core, kVehicle);
  const int cameraX = core.mem_r16s(kCamera + Layer::kScrollX);
  const int cameraY = core.mem_r16s(kCamera + Layer::kScrollY);
  const WorldPoint point{.x = cameraX + kChaserX, .y = cameraY + kChaserY};
  const int bottom = cameraY + kViewHeight;
  bool road = true;
  for (int x = point.x - box.halfWidth; road && x <= point.x + kChaserReach; x += kStride / 3) {
    int y = box.feet(point.y) - 2 * box.halfHeight;
    while (y < bottom && !terrain.floor({x, y})) {
      y += 8;
    }
    road = y < bottom && y >= box.feet(point.y) && !terrain.deadly({x, y});
  }
  place(core, kVehicle, point);
  place(core, body, point);
  core.mem_w8(kVehicle + kSubState, kChaserFalling);
  core.mem_w8(kVehicle + kStep, 0);
  chaserHold_ = road ? 0 : chaserHold_ - 1;
}

void VoidOut::checkDamage(Core &core) {
  const std::uint32_t body = core.r[kArg0];
  const std::uint32_t link = core.r[31];
  const auto original = [&] {
    core.r[kArg0] = body;
    psx::cpu::callOriginalResumingToReturn(core, "void_out::checkDamage original", kCheckDamage, link);
  };
  if (!on() || core.mem_r8(body + kIsClone) != 0) {
    original();
    return;
  }
  Seat &seat = this->seat(core);
  const std::uint8_t subState = core.mem_r8(body + kSubState);
  const auto part = static_cast<std::uint16_t>((core.mem_r8(StageWarp::kEngine + StageWarp::kStageOffset) << 8) |
                                               core.mem_r8(StageWarp::kEngine + StageWarp::kPartOffset));
  if (subState == kBeamIn || part != seat.part) {
    seat = Seat{};
    seat.part = part;
    seat.sinceVoid = kSettled;
    if (&seat == &seats_[0]) {
      pan_ = {};
      chaserHold_ = 0;
    }
  }
  if (subState == kBeamIn || subState == kBeamOut) {
    original();
    return;
  }
  const bool playerTwo = session(core).coop.projected();
  seat.sinceVoid = std::min(seat.sinceVoid + 1, kSettled);
  if (!playerTwo && riding(core, body) && !inArmor(core, body)) {
    holdChaser(core, body);
  }
  const Cause cause = causeOf(core, seat, body);
  seat.pending = Cause::None;
  if (cause == Cause::None) {
    original();
    if (core.mem_r8(body + kState) == kInControl) {
      remember(core, seat, body);
      if (!playerTwo) {
        pan(core, body);
      }
    }
    return;
  }
  // What still closes on the player just after a void-out may pass over them.
  if ((cause == Cause::Crushed || cause == Cause::Wall) && seat.sinceVoid < kSafeFrames) {
    const std::uint8_t contact = core.mem_r8(body + kContact);
    core.mem_w8(body + kContact, 0);
    original();
    core.mem_w8(body + kContact, contact);
    return;
  }
  const bool chaser = riding(core, body) && !inArmor(core, body);
  const int life = (core.mem_r8((chaser ? kVehicle : body) + kLife) & kLifeMask) - kCost;
  if (life > 0 && putBack(core, seat, body, cause, static_cast<std::uint8_t>(life))) {
    seat.sinceVoid = 0;
    core.r[31] = link;
    return;
  }
  core.mem_w8(body + kLife, kKilled);
  if (riding(core, body)) {
    core.mem_w8(kVehicle + kLife, kKilled);
  }
  original();
}

void VoidOut::guardKill(Core &core, std::uint32_t entry, Cause cause) {
  const std::uint32_t object = core.r[kArg0];
  const std::uint32_t player = guest::kPlayerAddress;
  const std::uint8_t before = core.mem_r8(player + kLife);
  const std::uint8_t vehicleBefore = core.mem_r8(kVehicle + kLife);
  psx::cpu::callOriginalResumingToReturn(core, "void_out::guardKill original", entry, core.r[31]);
  if (!on() || before == kKilled || (before & kLifeMask) == 0 || core.mem_r8(player + kLife) != kKilled ||
      core.mem_r8(player + kState) != kInControl) {
    return;
  }
  core.mem_w8(player + kLife, before);
  if (cause == Cause::Edge) {
    core.mem_w8(kVehicle + kLife, vehicleBefore);
  }
  if (entry == kArmorBounds) {
    core.mem_w8(object + kState, kRidden);
  }
  // A chaser being held is not where it fell any more: the check of that same frame still sees it there.
  if (chaserHold_ == 0) {
    seat(core).pending = cause;
  }
}

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kCheckDamage, "void_out::checkDamage", [](Core *active) {
    session(*active).voidOut.checkDamage(*active);
  });
  psx::cpu::installNativeOverride(core, kClampCamera, "void_out::clampCamera", [](Core *active) {
    session(*active).voidOut.guardKill(*active, kClampCamera, Cause::Pit);
  });
  psx::cpu::installNativeOverride(core, kCrusherWall, "void_out::crusherWall", [](Core *active) {
    session(*active).voidOut.guardKill(*active, kCrusherWall, Cause::Wall);
  });
  psx::cpu::installNativeOverride(core, kArmorBounds, "void_out::armorBounds", [](Core *active) {
    session(*active).voidOut.guardKill(*active, kArmorBounds, Cause::Pit);
  });
  psx::cpu::installNativeOverride(core, kChaserBounds, "void_out::chaserBounds", [](Core *active) {
    session(*active).voidOut.guardKill(*active, kChaserBounds, Cause::Edge);
  });
}

} // namespace x4::void_out
