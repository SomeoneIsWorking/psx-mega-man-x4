// SPDX-License-Identifier: AGPL-3.0-or-later
// derived from external/mmx4
//
// game_options.h - the game's own options as settings of the port's menu (docs/plans/0086). The player's settings file
// owns them and the game's values follow it, whatever a loaded save put there.
#pragma once

#include "title_settings.h"

class Core;

namespace x4::game_options {

// PSXPORT_X4_SPEAKERS: 0 stereo, 1 mono.
[[nodiscard]] psx::game::TitleIntSetting speakersSetting();

// Before a frame's guest work: gives the game the speakers where its own differ, and holds its button map at retail's,
// so an action of runtime/controls.h is what its name says; the player changes the keys and buttons there.
void onFieldStart(Core &core);

} // namespace x4::game_options
