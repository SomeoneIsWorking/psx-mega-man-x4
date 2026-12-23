#include "auto_charge.h"

#include "core.h"
#include "enhancements.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "player_object.h"
#include "resumable_guest_call.h"

#include <cstdint>

namespace x4::auto_charge {
namespace {

constexpr int kArg0 = 4;

// Charges the shot while the fire button is held and drops the charge on a press or a release, after the player's
// update has fired; a press fires whatever charge the last frame left (0x80037104, 0x8003795C). $a0 = the player.
constexpr std::uint32_t kCharge = 0x80037FF0u;
// On the pause menu's close: drops the charge of a button that is no longer held.
constexpr std::uint32_t kKeepHeldCharge = 0x800385ECu;
constexpr std::uint32_t kStopSound = 0x80015930u;
constexpr std::uint32_t kPlayerSounds = 1u;
constexpr std::uint32_t kChargeSound = 7u;

// The player's own pad words, in the game's fixed button layout.
constexpr std::uint32_t kHeld = 0x7Cu;
constexpr std::uint32_t kPreviousHeld = 0x7Eu;
constexpr std::uint32_t kPressed = 0x80u;
constexpr std::uint16_t kFire = 0x10u;
constexpr std::uint32_t kWeapon = 0x93u; // 0 the X-Buster
constexpr std::uint32_t kLevel = 0x9Bu;  // 0 to 2, of the fire button; the special button's follows
constexpr std::uint8_t kFull = 2;

// The fire button is up, stays up and X charges what he carries.
bool charges(Core &core, std::uint32_t player) {
  const AutoCharge mode = autoCharge();
  if (mode == AutoCharge::Off || core.mem_r8(player + guest::PlayerOffsets::kCharacter) != 0 ||
      (mode == AutoCharge::Buster && core.mem_r8(player + kWeapon) != 0)) {
    return false;
  }
  return ((core.mem_r16(player + kHeld) | core.mem_r16(player + kPreviousHeld) | core.mem_r16(player + kPressed)) &
          kFire) == 0;
}

// Runs `body` with the fire button shown held to it when X charges by himself.
template <typename Body> void withHeldFire(Core &core, std::uint32_t player, Body body) {
  if (!charges(core, player)) {
    body();
    return;
  }
  const std::uint16_t held = core.mem_r16(player + kHeld);
  const std::uint16_t previous = core.mem_r16(player + kPreviousHeld);
  core.mem_w16(player + kHeld, held | kFire);
  core.mem_w16(player + kPreviousHeld, previous | kFire);
  body();
  core.mem_w16(player + kHeld, held);
  core.mem_w16(player + kPreviousHeld, previous);
}

bool full(Core &core, std::uint32_t player) {
  return core.mem_r8(player + kLevel) == kFull || core.mem_r8(player + kLevel + 1u) == kFull;
}

void charge(Core *core) {
  const std::uint32_t player = core->r[kArg0];
  const std::uint32_t link = core->r[31];
  const bool wasFull = full(*core, player);
  withHeldFire(*core, player, [&] {
    psx::cpu::callOriginalResumingToReturn(*core, "auto_charge::charge original", kCharge, link);
  });
  if (!wasFull && full(*core, player) && enhancementOn(quietChargeCvar())) {
    psx::cpu::callGuestNow(*core, "auto_charge::charge", kStopSound, kPlayerSounds, kChargeSound);
    core->r[31] = link;
  }
}

void keepHeldCharge(Core *core) {
  const std::uint32_t link = core->r[31];
  withHeldFire(*core, guest::kPlayerAddress, [&] {
    psx::cpu::callOriginalResumingToReturn(*core, "auto_charge::keepHeldCharge original", kKeepHeldCharge, link);
  });
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kCharge, "auto_charge::charge", charge);
  psx::cpu::installNativeOverride(core, kKeepHeldCharge, "auto_charge::keepHeldCharge", keepHeldCharge);
}

} // namespace x4::auto_charge
