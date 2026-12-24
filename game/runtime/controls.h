// controls.h - Mega Man X4's controls: keyboard, controller and touch screen. docs/controls.md gives the reasons.
#pragma once

#include "key_layout.h"
#include "touch_layout.h"

namespace x4 {

psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();

} // namespace x4
