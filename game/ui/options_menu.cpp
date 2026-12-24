// SPDX-License-Identifier: AGPL-3.0-or-later
// derived from external/mmx4
#include "options_menu.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "player_object.h"

#include "runtime/session.h"

#include <lucent/log.h>

namespace x4::options_menu {
namespace {

constexpr int kArg0 = 4;

constexpr std::uint32_t kRow = 2u; // of the title object, the title menu's row
constexpr std::uint8_t kOptionRow = 2;

// The pause menu's object: +5 the column being run. OPTION is a column of its own, which hands back to the
// one it stands in.
constexpr std::uint32_t kPauseOption = 0x80030DF8u;
constexpr std::uint32_t kPauseDraw = 0x80023D90u;
constexpr std::uint32_t kColumn = 5u;
constexpr std::uint8_t kRightColumn = 2;

constexpr std::uint32_t kFrameCounter = 0x80141BD8u;
constexpr std::uint32_t kFading = 0x80141BDCu;
constexpr std::uint32_t kPlaySound = 0x8001540Cu;
constexpr std::uint32_t kConfirmSound = 0x22u;
constexpr std::uint16_t kConfirm = 0x840u; // Start, Cross

void open(Core &core) {
  core.game->rml_overlay.setVisible(true);
  lucent::info("x4-options", "OPTION opens the port's menu");
}

} // namespace

bool OptionsMenu::titleInput(Core &core, std::uint32_t title) {
  if (core.mem_r8(kFading) != 0 || core.mem_r8(title + kRow) != kOptionRow) {
    return false;
  }
  if ((core.mem_r16(guest::kPadPressedP1) & kConfirm) == 0) {
    return false;
  }
  psx::cpu::callGuestNow(core, "options_menu", kPlaySound, 0u, kConfirmSound, 0u);
  open(core);
  return true;
}

bool OptionsMenu::waits(Core &core) const {
  return waiting_ && core.mem_r32(kFrameCounter) - waitedIn_ <= 1u;
}

void OptionsMenu::wait(Core &core) {
  waiting_ = true;
  waitedIn_ = core.mem_r32(kFrameCounter);
}

void OptionsMenu::pauseOption(Core &core, std::uint32_t bar) {
  if (!waits(core)) {
    open(core);
  } else if (!core.game->rml_overlay.visible()) {
    waiting_ = false;
    core.mem_w8(bar + kColumn, kRightColumn);
    return; // the pause menu draws itself once a column of its own is back
  }
  wait(core);
  psx::cpu::callGuestNow(core, "options_menu", kPauseDraw);
}

namespace {

void pauseOption(Core *core) {
  const std::uint32_t link = core->r[31];
  session(*core).optionsMenu.pauseOption(*core, core->r[kArg0]);
  core->r[31] = link;
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kPauseOption, "options_menu::pauseOption", pauseOption);
}

} // namespace x4::options_menu
