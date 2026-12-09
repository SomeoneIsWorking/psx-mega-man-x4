// SPDX-License-Identifier: AGPL-3.0-or-later
// sequence_skip.h - Start skips a dialogue by feeding the game its own advance input, and a non-interactive engine
// screen by entering that screen's own closing step.
// Every dialogue box runs through one update, 0x80022730 (the Hunter H.Q. briefing 0x8002F4C4, engine state 3
// sub-state 10 0x8002F698, and in a stage 0x80021D20): a page types out, then waits for a face-button edge. While
// Start is held the Cross edge is raised on a fixed field cadence, so the retail owner runs every page to its end.
#pragma once

#include <array>
#include <cstdint>

class Core;

namespace x4::sequence_skip {

// abc_object (0x8013BC28): +0xC is nonzero while a dialogue runs (0x8002217C sets it, 0x80022730 clears it).
inline constexpr std::uint32_t kDialogueActive = 0x8013BC34u;
// Nonzero while a screen fade runs (0x800129A4 in, 0x800129F0 out); a fade-out is refused while it is set.
inline constexpr std::uint32_t kFadeBusy = 0x80141BDCu;

// Guest button words (`~packet`, bytes 2-3 of the libpad record): Start is bit 3 of byte 2, Cross bit 6 of byte 3.
inline constexpr std::uint16_t kStartMask = 0x0800u;
inline constexpr std::uint16_t kCrossMask = 0x0040u;

// A page finishes typing and then waits for the edge, so a held Cross would not advance; one edge per cadence does.
inline constexpr std::uint32_t kAdvanceCadence = 4;

// An engine screen (state, sub-state) whose `steps` (bit per step) only wait on timers and animations; a Start edge
// on the screen enters `closing`, the step that starts the screen's own fade-out and hands over to the next state, at
// the first of those steps with no fade running.
struct Screen {
  const char *name;
  std::uint8_t state;
  std::uint8_t subState;
  std::uint16_t steps;
  std::uint8_t closing;
  // Engine +4, the step timer `closing` counts down before it fades; 0 leaves it alone.
  std::int16_t closingTimer;
};

inline constexpr std::array<Screen, 2> kScreens{{
    // Engine state 7 0x8001FAFC: sub-state 1 (steps 0x800F23B8) slides the hunter and boss in (0x8001F488, flash
    // 0x8001F634, any button 0x8001F6E8), plays the weapon jingle (0x8001F798, 0x8001F850) and names the weapon in a
    // dialogue (0x8001F93C waits for it). Step 6 0x8001F968 fades out into sub-state 2, which grants the weapon
    // (engine +0x59 bit, 0x80141981, 0x8001FA24) and enters state 9.
    {"weapon get", 7, 1, 0x001Fu, 6, 0},
    // Engine state 3 sub-state 11 0x8002FBDC (steps 0x800F487C): the boss presentation that stage select's exit
    // 0x8002EDD4 enters for a boss not yet beaten, on stage 0xD part 1. Steps 3-7 slide, flash and hold the boss; step
    // 8 0x8002FAE4 fades out when its timer ends and step 9 0x8002FB54 restores the stage and enters state 4. Step 6
    // 0x8002F9EC waits out the white flash and then clears the filter and 0x8013E188, so it is left to finish.
    {"boss presentation", 3, 11, 0x00B8u, 8, 1},
}};

class SequenceSkip {
public:
  // A dialogue is up and its update runs this field.
  static bool inDialogue(Core &core);

  // Runs after the retail pad route of every field and rewrites its Cross held/edge words while skipping.
  void afterPadRoute(Core &core);
  // Engine (state, sub-state, step) and the player's phase on the x4-skip debug channel, with or without the knob.
  void traceEngine(Core &core);

  std::uint32_t fieldsSkipped() const {
    return fields_;
  }

private:
  // The skippable screen the engine is on (state and sub-state), or nullptr.
  static const Screen *screenOn(Core &core);
  void skipScreen(Core &core, bool startPressed);

  std::uint32_t fields_ = 0;
  // A Start edge waits on its screen for a skippable step with no fade running.
  const Screen *pending_ = nullptr;
  std::uint32_t engineTrace_ = ~0u;
};

} // namespace x4::sequence_skip
