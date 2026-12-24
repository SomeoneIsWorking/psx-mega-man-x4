// SPDX-License-Identifier: AGPL-3.0-or-later
// derived from external/mmx4
//
// options_menu.h - OPTION, in the title menu and in the pause menu, opens the port's menu (assets/menu) over the screen
// it was chosen on, which is there again when it closes (docs/plans/0086). The retail option screen and button
// configuration are no longer opened.
#pragma once

#include <cstdint>

class Core;

namespace x4::options_menu {

class OptionsMenu {
public:
  // The title menu's input step, `title` its object. True when the step is done here.
  static bool titleInput(Core &core, std::uint32_t title);
  // One frame of the pause menu's OPTION step; `bar` is the pause menu's object.
  void pauseOption(Core &core, std::uint32_t bar);

private:
  [[nodiscard]] bool waits(Core &core) const;
  void wait(Core &core);

  bool waiting_ = false; // the pause menu, behind the port's
  // The game's frame it last waited in; a wait that skipped frames was left by a warp or a loaded state.
  std::uint32_t waitedIn_ = 0;
};

void registerOverrides(Core &core);

} // namespace x4::options_menu
