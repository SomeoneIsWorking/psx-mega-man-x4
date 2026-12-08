// SPDX-License-Identifier: AGPL-3.0-or-later
// stage_autosave.h - the between-stage save prompt answered by the game's own save routine.
// After a stage is cleared, engine state 9 sub-state 0 (0x80020B1C) asks "save?" (YES goes to the card menu, engine
// state 12, whose slot state 8 (0x8001A710) fills the buffer 0x8001C07C and writes it 0x8001C4B4). The override skips
// the question: it runs that same fill and write on card 1, keeps the file with its backups (psxport CardAutosave) and
// moves the engine to sub-state 4, where the retail NO answer leaves for engine state 3.
#pragma once

#include <cstdint>

class Core;

namespace x4::save {

// The file name the retail save routine opens and the bytes it writes (0x8001C8F4).
inline constexpr const char *kFileName = "BASLUS-00561";
inline constexpr std::uint32_t kFileBytes = 0x2000;

void registerOverrides(Core &core);

} // namespace x4::save
