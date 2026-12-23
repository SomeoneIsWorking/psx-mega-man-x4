// stage_warp.h — a stage/part arrival of the warp catalogue.
#pragma once

#include <array>
#include <cstdint>
#include <string>

class Core;

namespace x4 {

// Enters a stage the way FUN_800200D4 does: stage, part and checkpoint written, then engine state 4, whose loader
// FUN_80013014 loads the part's archives, or for the part already running state 5 (FUN_8001FC20), the setup retail's
// respawn after a death takes without reloading them. The checkpoint picks the room entry FUN_80028BF0 takes. State 4
// (0x8001FBE0) clears the checkpoint after its load, so a checkpoint in another part is written again at the boundary
// where state 5 is next, as a respawn finds it. Armed between frames, applied at the next frame boundary, and legal
// only while a stage is running.
class StageWarp final {
public:
  struct Arrival {
    std::uint32_t stage = 0;
    std::uint32_t part = 0;
    std::uint32_t checkpoint = 0;
  };

  // engine_obj: +0 state, +1 sub-state, +2 step, +0xC stage, +0xD part, +0xF stage-end cause,
  // +0x1D checkpoint (set by the checkpoint object FUN_800B6A90 from its +2 low nibble), +0x1E checkpoint marker.
  static constexpr std::uint32_t kEngine = 0x801721C0u;
  static constexpr std::uint32_t kStateOffset = 0x00u;
  static constexpr std::uint32_t kSubStateOffset = 0x01u;
  static constexpr std::uint32_t kStepOffset = 0x02u;
  static constexpr std::uint32_t kStageOffset = 0x0Cu;
  static constexpr std::uint32_t kPartOffset = 0x0Du;
  static constexpr std::uint32_t kStageEndOffset = 0x0Fu;
  static constexpr std::uint32_t kStageIntroOffset = 0x1Cu;  // nonzero from the stage setup until X lands from READY
  static constexpr std::uint32_t kPlayerPhase = 0x801418CCu; // 3: the stage-end phase read by 0x8001FF8C
  static constexpr std::uint8_t kStageCleared = 1;
  static constexpr std::uint8_t kPhaseStageEnd = 3;
  static constexpr std::uint32_t kCheckpointOffset = 0x1Du;
  static constexpr std::uint32_t kCheckpointMarkerOffset = 0x1Eu;
  // Engine state 3 runs the front end; its sub-state 11 (0x8002FBDC) is the boss presentation stage select's exit
  // 0x8002EDD4 enters, on stage 0xD part 1.
  static constexpr std::uint8_t kFrontEnd = 3;
  static constexpr std::uint8_t kBossPresentation = 11;
  static constexpr std::uint8_t kLoadStage = 4;
  static constexpr std::uint8_t kSetUpStage = 5;
  static constexpr std::uint8_t kInStage = 6;
  static constexpr std::uint8_t kPlaying = 0;   // engine state 6 sub-state 0, FUN_8001FF8C
  static constexpr std::uint8_t kPauseMenu = 2; // engine state 6 sub-state 2, 0x80020368
  // The pause menu's object (bar_object): +4 state (0 opening, 1 the menu, 2 closing), +5 step.
  static constexpr std::uint32_t kPauseObject = 0x801754A0u;
  static constexpr std::uint32_t kPartCount = 2;
  // Door objects: list 0x80165A30..0x80166BB0, stride 0x8C (run by 0x8002174C through 0x800F2910); +0 active,
  // +1 type (8: the door 0x800C1994), +4 state (1: closed, waiting for X), +5 step, +0xA x.
  static constexpr std::uint32_t kDoorList = 0x80165A30u;
  static constexpr std::uint32_t kDoorListEnd = 0x80166BB0u;
  static constexpr std::uint32_t kDoorStride = 0x8Cu;
  static constexpr std::uint8_t kDoorType = 8;
  static constexpr std::uint8_t kDoorClosed = 1;
  // X's object 0x801418C8: +8 x, +0xC y (16.16), +0x18 and +0x1C the previous x and y the room entry 0x80028BF0
  // also sets.
  static constexpr std::uint32_t kPlayer = 0x801418C8u;
  static constexpr std::uint32_t kPositionX = 0x08u;
  static constexpr std::uint32_t kPositionY = 0x0Cu;
  static constexpr std::uint32_t kPreviousX = 0x18u;
  static constexpr std::uint32_t kPreviousY = 0x1Cu;
  static constexpr std::uint32_t kPlayerX = kPlayer + kPositionX + 2u;
  // An object's hitbox pointer: byte 0 x offset, byte 2 half-width, byte 3 half-height.
  static constexpr std::uint32_t kHitbox = 0x68u;
  static constexpr std::uint32_t kCameraRuns = 0x801419F4u; // camera 0x801419B0 +0x44
  // Stage ids 0..12; names from the MegaManX4Practice stage constants (docs/prior-art.md).
  static constexpr std::array<const char *, 13> kStageNames{"Intro",
                                                            "Web Spider",
                                                            "Frost Walrus",
                                                            "Split Mushroom",
                                                            "Magma Dragoon",
                                                            "Jet Stingray",
                                                            "Cyber Peacock",
                                                            "Storm Owl",
                                                            "Slash Beast",
                                                            "Colonel",
                                                            "Space Port",
                                                            "Final Weapon 1",
                                                            "Final Weapon 2"};

  // Room entries per stage and part, `[stage * 2 + part]`, each a list of checkpoint entries (FUN_80028BF0); a part
  // the stage lacks is 0. The lists lie back to back in table order and the last ends at the table.
  static constexpr std::uint32_t kRoomEntries = 0x800F42B4u;

  explicit StageWarp(Core &core) : core_(core) {}

  // The checkpoints of a stage's part, 0 when the stage has no such part.
  static std::uint32_t checkpointCount(Core &core, std::uint32_t stage, std::uint32_t part);

  static bool stageRunning(Core &core);
  // Arms the request; the returned text answers the client. The debug menu checked the range and stageRunning().
  std::string arm(const Arrival &arrival);
  // Arms the stage clear: at the next frame boundary the stage-end cause (engine +0xF) is 1 and the player's phase
  // word is 3, which the play sub-state 0x8001FF8C reads as the end of the stage (it fades out and runs 0x800200D4).
  std::string armClear();
  // Arms the door ahead of X: at the first frame boundary after X has landed from READY, X stands against the nearest
  // closed door right of him, so the door's touch test 0x800C1E7C touches and its own waiting step 0x800C1B98 starts
  // the entry (X's door walk, the door opening, the camera handed to the room behind it). Touched from further away,
  // the camera reaches the room before X passes and the door closes on him.
  std::string armDoor();
  // Arms a stand: at the first frame boundary after X has landed from READY, X stands at world point (`x`, `y`), set
  // as the room entry sets him; the camera follows him at its own step.
  std::string armStand(int x, int y);
  // Writes the armed request; the frame driver calls it only at a clean frame boundary.
  void applyArmed(std::uint32_t frame);

private:
  // X's x and the previous x the room entry also sets.
  void placePlayer(int x);

  Core &core_;
  bool armed_ = false;
  bool clearArmed_ = false;
  // The checkpoint state 4 cleared, written when state 5 is next.
  bool checkpointPending_ = false;
  bool doorArmed_ = false;
  bool standArmed_ = false;
  int standX_ = 0;
  int standY_ = 0;
  Arrival arrival_;
};

} // namespace x4
