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

// Before a frame's guest work: gives the game the speakers and the buttons where its own differ, and keeps the buttons
// the player gives in the retail configuration (PSXPORT_X4_BUTTONS).
void onFieldStart(Core &core);

} // namespace x4::game_options
