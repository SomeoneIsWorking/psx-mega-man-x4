// SPDX-License-Identifier: AGPL-3.0-or-later
// derived from external/mmx4
//
// options_menu.h - OPTION, in the title menu and in the pause menu, opens the port's menu (assets/menu) over the screen
// it was chosen on, which is there again when it closes (docs/plans/0086). The retail option screen is no longer
// opened; the retail button configuration is one of the menu's rows and leads back to it.
#pragma once

#include "title_settings.h"

#include <cstdint>

class Core;

namespace x4::options_menu {

// The row that leads to the retail button configuration; it holds no setting.
[[nodiscard]] psx::game::TitleIntSetting buttonSetupRow();

class OptionsMenu {
public:
  // The title menu's input step, `title` its object. True when the step is done here.
  bool titleInput(Core &core, std::uint32_t title);
  // The title menu's row was taken and the picture is black: the button configuration comes next.
  static void enterButtonSetup(Core &core, std::uint32_t title);
  // The button configuration closed onto the retail option screen, which is left at once for the title menu.
  void leaveButtonSetup(Core &core, std::uint32_t title);
  // The title menu comes back from the button configuration, so it opens on OPTION.
  [[nodiscard]] bool returning() const {
    return returning_;
  }

  // One frame of the pause menu's OPTION step; `bar` is the pause menu's object.
  void pauseOption(Core &core, std::uint32_t bar);

  // Whether the button configuration can be reached from where the menu is open.
  [[nodiscard]] bool offersButtonSetup(Core &core) const;

private:
  [[nodiscard]] bool waits(Core &core) const;
  void wait(Core &core);

  bool returning_ = false;
  // The pause menu waits behind the menu, or shows the button configuration and gets the menu back after it.
  enum class Pause : std::uint8_t { Idle, Waits, InSetup };
  Pause pause_ = Pause::Idle;
  // The game's frame it last waited in; a wait that skipped frames was left by a warp or a loaded state.
  std::uint32_t waitedIn_ = 0;
};

void registerOverrides(Core &core);

} // namespace x4::options_menu
