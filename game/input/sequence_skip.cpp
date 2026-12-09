// SPDX-License-Identifier: AGPL-3.0-or-later
#include "sequence_skip.h"

#include "core.h"
#include "player_object.h"
#include "stage_warp.h"
#include "vram_rect_queue.h"

#include <lucent/log.h>

namespace x4::sequence_skip {
namespace {

std::uint8_t engineByte(Core &core, std::uint32_t offset) {
  return core.mem_r8(StageWarp::kEngine + offset);
}

} // namespace

// The pause menu reads the pad itself (0x80035EF0) and the dialogue update does not run, so a raised Cross would pick
// a menu row.
bool SequenceSkip::inDialogue(Core &core) {
  const bool paused = engineByte(core, StageWarp::kStateOffset) == StageWarp::kInStage &&
                      engineByte(core, StageWarp::kSubStateOffset) == StageWarp::kPauseMenu;
  return core.mem_r8(kDialogueActive) != 0 && !paused;
}

const Screen *SequenceSkip::screenOn(Core &core) {
  const std::uint8_t state = engineByte(core, StageWarp::kStateOffset);
  const std::uint8_t subState = engineByte(core, StageWarp::kSubStateOffset);
  for (const Screen &screen : kScreens) {
    if (screen.state == state && screen.subState == subState) {
      return &screen;
    }
  }
  return nullptr;
}

void SequenceSkip::skipScreen(Core &core, bool startPressed) {
  const Screen *screen = screenOn(core);
  if (screen == nullptr) {
    pending_ = nullptr;
    return;
  }
  if (startPressed) {
    pending_ = screen;
  }
  const std::uint8_t step = engineByte(core, StageWarp::kStepOffset);
  if (pending_ != screen || step >= 16 || (screen->steps & (1u << step)) == 0 ||
      core.mem_r8(kDialogueActive) != 0 || core.mem_r8(kFadeBusy) != 0) {
    return;
  }
  pending_ = nullptr;
  if (screen->closingTimer != 0) {
    core.mem_w16(StageWarp::kEngine + 4u, static_cast<std::uint16_t>(screen->closingTimer));
  }
  core.mem_w8(StageWarp::kEngine + StageWarp::kStepOffset, screen->closing);
  lucent::info("x4-skip", "{} skipped at field {} from step {}", screen->name, core.mem_r32(vram_rect::kFieldCounter), step);
}

void SequenceSkip::traceEngine(Core &core) {
  const std::uint32_t now = (core.mem_r32(StageWarp::kEngine) & 0x00FFFFFFu) |
                            (static_cast<std::uint32_t>(core.mem_r8(StageWarp::kPlayerPhase)) << 24);
  if (now == engineTrace_) {
    return;
  }
  engineTrace_ = now;
  lucent::debug("x4-skip",
                "field {} engine {}/{}/{} phase {}",
                core.mem_r32(vram_rect::kFieldCounter),
                now & 0xFFu,
                (now >> 8) & 0xFFu,
                (now >> 16) & 0xFFu,
                now >> 24);
}

void SequenceSkip::afterPadRoute(Core &core) {
  const guest::PadLens pad(core, guest::kPadHeldP1);
  skipScreen(core, (pad.pressed() & kStartMask) != 0);
  if (!inDialogue(core) || (pad.held() & kStartMask) == 0) {
    fields_ = 0;
    return;
  }
  const bool advance = fields_ % kAdvanceCadence == 0;
  ++fields_;
  if (!advance) {
    return;
  }
  const std::uint16_t held = pad.held();
  const std::uint16_t previous = pad.previous();
  core.mem_w16(guest::kPadHeldP1, static_cast<std::uint16_t>(held | kCrossMask));
  core.mem_w16(guest::kPadPressedP1,
               static_cast<std::uint16_t>(pad.pressed() | ((previous & kCrossMask) == 0 ? kCrossMask : 0)));
}

} // namespace x4::sequence_skip
