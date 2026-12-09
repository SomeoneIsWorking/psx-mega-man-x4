#include "stage_warp.h"

#include "core.h"

#include <lucent/log.h>

namespace x4 {

std::string StageWarp::armDoor() {
  doorArmed_ = true;
  return "ok: boss door armed";
}

bool StageWarp::stageRunning(Core &core) {
  return core.mem_r8(kEngine + kStateOffset) == kInStage && core.mem_r8(kEngine + kSubStateOffset) == kPlaying;
}

std::uint32_t StageWarp::checkpointCount(Core &core, std::uint32_t stage, std::uint32_t part) {
  const std::uint32_t list = core.mem_r32(kRoomEntries + (stage * kPartCount + part) * 4u);
  if (list == 0) {
    return 0;
  }
  std::uint32_t end = kRoomEntries;
  for (std::uint32_t slot = 0; slot < kStageNames.size() * kPartCount; ++slot) {
    const std::uint32_t other = core.mem_r32(kRoomEntries + slot * 4u);
    if (other > list && other < end) {
      end = other;
    }
  }
  return (end - list) / 4u;
}

std::string StageWarp::arm(const Arrival &arrival) {
  arrival_ = arrival;
  armed_ = true;
  return lucent::format("ok: warp armed for stage {} ({}) part {} checkpoint {}",
                        arrival_.stage,
                        kStageNames[arrival_.stage],
                        arrival_.part,
                        arrival_.checkpoint);
}

std::string StageWarp::armClear() {
  clearArmed_ = true;
  return "ok: stage clear armed";
}

void StageWarp::applyArmed(std::uint32_t frame) {
  if (checkpointPending_ && core_.mem_r8(kEngine + kStateOffset) == kSetUpStage) {
    checkpointPending_ = false;
    core_.mem_w8(kEngine + kCheckpointOffset, static_cast<std::uint8_t>(arrival_.checkpoint));
  }
  // The door hands the room over through the camera (0x80027850), which runs only once X has landed from READY
  // (0x800359FC clears engine +0x1C and sets the camera's run flag).
  if (doorArmed_ && core_.mem_r8(kEngine + kStageIntroOffset) == 0 && core_.mem_r8(kCameraRuns) != 0) {
    doorArmed_ = false;
    const auto playerX = static_cast<std::int16_t>(core_.mem_r16(kPlayerX));
    std::uint32_t nearest = 0;
    std::int16_t nearestX = 0;
    for (std::uint32_t door = kDoorList; door < kDoorListEnd; door += kDoorStride) {
      const auto x = static_cast<std::int16_t>(core_.mem_r16(door + 0xAu));
      if (core_.mem_r8(door) != 0 && core_.mem_r8(door + 1u) == kDoorType && core_.mem_r8(door + 4u) == kDoorClosed &&
          core_.mem_r8(door + 5u) == 0 && x > playerX && (nearest == 0 || x < nearestX)) {
        nearest = door;
        nearestX = x;
      }
    }
    if (nearest == 0) {
      lucent::error("x4-warp", "boss door dropped at f{}: no closed door right of X (x {})", frame, playerX);
    } else {
      // 0x800C1E7C touches when the hitbox centres (x + box byte 0) are at most the two half-widths (box byte 2) apart.
      const std::uint32_t doorBox = core_.mem_r32(nearest + kHitbox);
      const std::uint32_t playerBox = core_.mem_r32(kPlayer + kHitbox);
      const int doorCentre = nearestX + static_cast<std::int8_t>(core_.mem_r8(doorBox));
      const int reach = core_.mem_r8(doorBox + 2u) + core_.mem_r8(playerBox + 2u);
      const int standX = doorCentre - reach - static_cast<std::int8_t>(core_.mem_r8(playerBox));
      const std::uint32_t x = static_cast<std::uint32_t>(standX) << 16;
      core_.mem_w32(kPlayer + kPositionX, x);
      core_.mem_w32(kPlayer + kPreviousX, x);
      lucent::info("x4-warp", "X placed against door 0x{:08X} at x {} at f{}", nearest, nearestX, frame);
    }
  }
  if (clearArmed_) {
    clearArmed_ = false;
    if (!stageRunning(core_)) {
      lucent::error("x4-warp", "stage clear dropped at f{}: no stage is running", frame);
      return;
    }
    core_.mem_w8(kEngine + kStageEndOffset, kStageCleared);
    core_.mem_w8(kPlayerPhase, kPhaseStageEnd);
    lucent::info("x4-warp", "stage clear requested at f{}", frame);
    return;
  }
  if (!armed_) {
    return;
  }
  armed_ = false;
  const auto [stage, part, checkpoint] = arrival_;
  if (!stageRunning(core_)) {
    lucent::error("x4-warp", "stage {} part {} dropped at f{}: no stage is running", stage, part, frame);
    return;
  }
  const bool running = core_.mem_r8(kEngine + kStageOffset) == stage && core_.mem_r8(kEngine + kPartOffset) == part;
  core_.mem_w8(kEngine + kStageOffset, static_cast<std::uint8_t>(stage));
  core_.mem_w8(kEngine + kPartOffset, static_cast<std::uint8_t>(part));
  core_.mem_w8(kEngine + kCheckpointOffset, static_cast<std::uint8_t>(checkpoint));
  core_.mem_w8(kEngine + kStageEndOffset, 0);
  core_.mem_w8(kEngine + kCheckpointMarkerOffset, 0);
  core_.mem_w8(kEngine + kSubStateOffset, 0);
  core_.mem_w8(kEngine + kStepOffset, 0);
  core_.mem_w8(kEngine + kStateOffset, running ? kSetUpStage : kLoadStage);
  checkpointPending_ = !running && checkpoint != 0;
  lucent::info("x4-warp",
               "stage {} ({}) part {} checkpoint {} requested at f{}",
               stage,
               kStageNames[stage],
               part,
               checkpoint,
               frame);
}

} // namespace x4
