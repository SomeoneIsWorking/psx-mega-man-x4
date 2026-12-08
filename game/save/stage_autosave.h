// SPDX-License-Identifier: AGPL-3.0-or-later
// stage_autosave.h - saves kept as psxport CardAutosave host files: the stage-clear prompt answered by the game's own
// save routine, the title's CONTINUE loading the newest save, and every retail save recorded as a copy.
//
// Retail: after a stage clear engine state 9 sub-state 0 (0x80020B1C) asks "save?" (Yes enters the card menu, engine
// state 12, whose slot state 8 0x8001A710 fills the buffer 0x8001C07C and writes it 0x8001C4B4). The title menu
// (title object 0x80173C70, state 6, cursor +2; init 0x8001D7D0, decision 0x8001D9D0) sends CONTINUE to a screen that
// loads "the current data" (0x8001EE08: slot bytes 0x800F1D90 into the game by 0x8001C30C, then engine state 1) or the
// card menu.
//
// Here the prompt is skipped: the same fill and write run into a fresh file image, the bytes the write left on the card
// are kept as the newest copy and the card is put back as it was. A retail save is kept the same way. CONTINUE writes
// the newest copy's slot into the "current data" bytes and enters the retail load.
#pragma once

#include <cstdint>

class Core;

namespace x4::save {

// The file name the retail save routine opens and the bytes it writes (0x8001C8F4).
inline constexpr const char *kFileName = "BASLUS-00561";
inline constexpr std::uint32_t kFileBytes = 0x2000;

class StageAutosave {
public:
  static void registerOverrides(Core &core);

  // The retail save routine 0x8001C4B4 is running for the autosave, not for the player.
  bool writing = false;
};

} // namespace x4::save
