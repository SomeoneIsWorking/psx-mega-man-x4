// controls.h - Mega Man X4's controls: keyboard, controller and touch screen. docs/controls.md gives the reasons.
#pragma once

#include "escape_key.h"
#include "key_layout.h"
#include "touch_layout.h"

#include <cstdint>

class Core;

namespace x4 {

psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();
// Its buttons that mean something now: menus or a stage, and what the player carries.
std::uint32_t touchButtonsShown(Core &core);
// What Esc does now (psx::game::GameRuntime::escapeStep).
psx::input::EscapeStep escapeStep(Core &core);

} // namespace x4
