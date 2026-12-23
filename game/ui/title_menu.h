// title_menu.h - the title menu's LOAD GAME row, shown when there is a save (plan 0078). The three retail rows and
// their steps stay the guest's.
#pragma once

#include <cstdint>

class Core;

namespace x4::title_menu {

class TitleMenu {
public:
  // The menu was set up; `hasSaves` shows the row.
  void opened(bool hasSaves) {
    row_ = hasSaves;
  }
  [[nodiscard]] bool hasRow() const {
    return row_;
  }

private:
  bool row_ = false;
};

void registerOverrides(Core &core);

} // namespace x4::title_menu
