#include "quick_transitions.h"

#include "core.h"
#include "debug/stage_warp.h"
#include "enhancements.h"
#include "native_dispatch.h"
#include "player_object.h"
#include "resumable_guest_call.h"

#include <algorithm>

namespace x4::quick_transitions {
namespace {

constexpr int kArg0 = 4;
constexpr int kArg1 = 5;
constexpr int kArg2 = 6;

// The fades from and to black, $a0 = levels a frame of 256 (8 at every menu: 32 frames); the task 0x80012A3C runs them.
constexpr std::uint32_t kFadeIn = 0x800129A4u;
constexpr std::uint32_t kFadeOut = 0x800129F0u;
constexpr std::uint32_t kFadeQuicker = 4u;
constexpr std::uint32_t kFadeStepMost = 0x7Fu; // the step is an s8

// A menu is on screen: the pause menu, or any engine state but the stage and what leads into and out of it.
bool inMenu(Core &core) {
  constexpr std::uint8_t kWeaponGet = 7;
  constexpr std::uint8_t kFirstMovie = 10;
  constexpr std::uint8_t kLastMovie = 11;
  const std::uint8_t state = core.mem_r8(StageWarp::kEngine + StageWarp::kStateOffset);
  if (state == StageWarp::kInStage) {
    return core.mem_r8(StageWarp::kEngine + StageWarp::kSubStateOffset) == StageWarp::kPauseMenu;
  }
  return state != StageWarp::kLoadStage && state != StageWarp::kSetUpStage && state != kWeaponGet &&
         state != kFirstMovie && state != kLastMovie;
}

template <std::uint32_t Fade> void fade(Core *core) {
  if (enhancementOn(fastFadesCvar()) && inMenu(*core)) {
    core->r[kArg0] = std::min(core->r[kArg0] * kFadeQuicker, kFadeStepMost);
  }
  psx::cpu::callOriginalResumingToReturn(*core, "quick_transitions::fade original", Fade, core->r[31]);
}

// The passage of a touched door (type 8, state 1), a step (+5) a frame: 0 closed, 1 the player stops, 2 it opens,
// 3 the player walks (0xA400 of a pixel a frame) until the camera stands in the next room, 4 it closes.
constexpr std::uint32_t kDoorPassage = 0x800C1B54u;
constexpr std::uint32_t kDoorState = 4u;
constexpr std::uint32_t kDoorStep = 5u;
constexpr std::uint8_t kDoorOpens = 2;
constexpr std::uint8_t kDoorWalk = 3;
constexpr int kDoorQuicker = 3;

void doorPassage(Core *core) {
  const std::uint32_t door = core->r[kArg0];
  const std::uint32_t arg1 = core->r[kArg1];
  const std::uint32_t arg2 = core->r[kArg2];
  const std::uint32_t link = core->r[31];
  const std::uint8_t step = core->mem_r8(door + kDoorStep);
  const int times = step >= kDoorOpens && enhancementOn(fastDoorsCvar()) ? kDoorQuicker : 1;
  for (int i = 0; i < times; ++i) {
    core->r[kArg0] = door;
    core->r[kArg1] = arg1;
    core->r[kArg2] = arg2;
    psx::cpu::callOriginalResumingToReturn(*core, "quick_transitions::doorPassage original", kDoorPassage, link);
    if (core->mem_r8(door + kDoorStep) != step || core->mem_r8(door + kDoorState) != StageWarp::kDoorClosed) {
      return;
    }
  }
}

// Moves the camera's x bounds toward their targets, +0x47 columns a frame, and carries the camera with them
// ($a0 = the camera).
constexpr std::uint32_t kMoveBoundsX = 0x80028690u;
constexpr std::uint32_t kBoundStep = 0x47u;

bool walkingThroughDoor(Core &core) {
  for (std::uint32_t door = StageWarp::kDoorList; door < StageWarp::kDoorListEnd; door += StageWarp::kDoorStride) {
    if (core.mem_r8(door) != 0 && core.mem_r8(door + 1u) == StageWarp::kDoorType &&
        core.mem_r8(door + kDoorState) == StageWarp::kDoorClosed && core.mem_r8(door + kDoorStep) == kDoorWalk) {
      return true;
    }
  }
  return false;
}

void moveBoundsX(Core *core) {
  const std::uint32_t step = core->r[kArg0] + kBoundStep;
  const bool quick = enhancementOn(fastDoorsCvar()) && walkingThroughDoor(*core);
  const std::uint8_t retail = core->mem_r8(step);
  if (quick) {
    core->mem_w8(step, static_cast<std::uint8_t>(retail * kDoorQuicker));
  }
  psx::cpu::callOriginalResumingToReturn(*core, "quick_transitions::moveBoundsX original", kMoveBoundsX, core->r[31]);
  if (quick) {
    core->mem_w8(step, retail);
  }
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kFadeIn, "quick_transitions::fadeIn", fade<kFadeIn>);
  psx::cpu::installNativeOverride(core, kFadeOut, "quick_transitions::fadeOut", fade<kFadeOut>);
  psx::cpu::installNativeOverride(core, kDoorPassage, "quick_transitions::doorPassage", doorPassage);
  psx::cpu::installNativeOverride(core, kMoveBoundsX, "quick_transitions::moveBoundsX", moveBoundsX);
}

} // namespace x4::quick_transitions
