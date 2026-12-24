// SPDX-License-Identifier: AGPL-3.0-or-later
// derived from external/mmx4
#include "options_menu.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "player_object.h"
#include "resumable_guest_call.h"

#include "runtime/session.h"

#include <lucent/log.h>

#include <array>
#include <string>

namespace x4::options_menu {
namespace {

constexpr int kArg0 = 4;

// The title object: +0 the state, +1 its step, +2 the title menu's row.
constexpr std::uint32_t kTitleObject = 0x80173C70u;
constexpr std::uint32_t kStep = 1u;
constexpr std::uint32_t kRow = 2u;
constexpr std::uint8_t kMenuState = 6;
constexpr std::uint8_t kConfigState = 10; // the button configuration 0x8002A41C, which ends in state 8
constexpr std::uint8_t kInputStep = 1;
constexpr std::uint8_t kChosenStep = 2;
constexpr std::uint8_t kOptionRow = 2;

constexpr std::uint32_t kOptionScreen = 0x8001EC34u; // title state 8
// ($a0 = title object) on a black screen: with the cursor off the first row, back to the title menu.
constexpr std::uint32_t kLeaveOptionScreen = 0x8001EBA0u;
constexpr std::uint32_t kCursor = 0x80141BDFu;
constexpr std::uint8_t kExitRow = 2;

constexpr std::uint32_t kClearObjects = 0x8001D134u;
constexpr std::uint32_t kMenuPalette = 0x8001E980u; // (0) the menus' palette
constexpr std::array<std::uint32_t, 3> kLayersShown{0x801419B3u, 0x80141A07u, 0x80141A5Bu};

// The pause menu's object: +5 the column being run, +6 its step. The OPTION column fades out, runs the button
// configuration and fades in again, then hands back to the column OPTION stands in.
constexpr std::uint32_t kPauseOption = 0x80030DF8u;
constexpr std::uint32_t kPauseDraw = 0x80023D90u;
constexpr std::uint32_t kColumn = 5u;
constexpr std::uint32_t kColumnStep = 6u;
constexpr std::uint8_t kOptionColumn = 5;
constexpr std::uint8_t kRightColumn = 2;

constexpr std::uint32_t kFrameCounter = 0x80141BD8u;
constexpr std::uint32_t kFading = 0x80141BDCu;
constexpr std::uint32_t kFadeOut = 0x800129F0u;
constexpr std::uint32_t kFadeStep = 8u;
constexpr std::uint32_t kPlaySound = 0x8001540Cu;
constexpr std::uint32_t kConfirmSound = 0x22u;
constexpr std::uint16_t kConfirm = 0x840u; // Start, Cross

constexpr const char *kButtonSetup = "button_setup";
psx::config::Var<long> cvButtonSetup("PSXPORT_X4_BUTTON_SETUP", 0, psx::config::kRunOnly);
const psx::config::Registration kRegistration{cvButtonSetup};
constexpr std::array<const char *, 2> kNoValue{"", ""};

void open(Core &core) {
  core.game->rml_overlay.setVisible(true);
  lucent::info("x4-options", "OPTION opens the port's menu");
}

void openOnButtonSetup(Core &core) {
  core.game->rml_overlay.revealMenuRow(std::string("title:") + kButtonSetup);
}

// The button setup row was pressed: the menu makes way.
bool takeSetupPress(Core &core) {
  if (cvButtonSetup.get() == 0) {
    return false;
  }
  cvButtonSetup.set(0, psx::config::Layer::Value);
  core.game->rml_overlay.setVisible(false);
  lucent::info("x4-options", "the menu makes way for the button configuration");
  return true;
}

} // namespace

psx::game::TitleIntSetting buttonSetupRow() {
  return {.id = kButtonSetup,
          .label = "Button setup",
          .unit = "",
          .var = &cvButtonSetup,
          .range = {.min = 0, .max = 1, .step = 1},
          .labels = kNoValue};
}

bool OptionsMenu::titleInput(Core &core, std::uint32_t title) {
  if (core.mem_r8(kFading) != 0 || core.mem_r8(title + kRow) != kOptionRow) {
    return false;
  }
  if (returning_) {
    returning_ = false;
    openOnButtonSetup(core);
    return true;
  }
  if (takeSetupPress(core)) {
    psx::cpu::callGuestNow(core, "options_menu", kFadeOut, kFadeStep);
    core.mem_w8(title + kStep, kChosenStep);
    return true;
  }
  if ((core.mem_r16(guest::kPadPressedP1) & kConfirm) == 0) {
    return false;
  }
  psx::cpu::callGuestNow(core, "options_menu", kPlaySound, 0u, kConfirmSound, 0u);
  open(core);
  return true;
}

// As the retail option screen leaves the title's picture for its own.
void OptionsMenu::enterButtonSetup(Core &core, std::uint32_t title) {
  psx::cpu::callGuestNow(core, "options_menu", kClearObjects);
  for (const std::uint32_t layer : kLayersShown) {
    core.mem_w8(layer, 0);
  }
  psx::cpu::callGuestNow(core, "options_menu", kMenuPalette, 0u);
  core.mem_w32(title, kConfigState);
}

void OptionsMenu::leaveButtonSetup(Core &core, std::uint32_t title) {
  core.mem_w8(kCursor, kExitRow);
  psx::cpu::callGuestNow(core, "options_menu", kLeaveOptionScreen, title);
  returning_ = true;
}

bool OptionsMenu::waits(Core &core) const {
  return pause_ == Pause::Waits && core.mem_r32(kFrameCounter) - waitedIn_ <= 1u;
}

void OptionsMenu::wait(Core &core) {
  pause_ = Pause::Waits;
  waitedIn_ = core.mem_r32(kFrameCounter);
}

void OptionsMenu::pauseOption(Core &core, std::uint32_t bar) {
  if (core.mem_r8(bar + kColumnStep) != 0) {
    psx::cpu::callOriginalResumingToReturn(core, "options_menu::pauseOption original", kPauseOption, core.r[31]);
    if (pause_ != Pause::InSetup || core.mem_r8(bar + kColumn) == kOptionColumn) {
      return;
    }
    core.mem_w8(bar + kColumn, kOptionColumn);
    openOnButtonSetup(core);
    wait(core);
  } else if (!waits(core)) {
    open(core);
    wait(core);
  } else if (takeSetupPress(core)) {
    pause_ = Pause::InSetup;
    psx::cpu::callOriginalResumingToReturn(core, "options_menu::pauseOption original", kPauseOption, core.r[31]);
    return;
  } else if (!core.game->rml_overlay.visible()) {
    pause_ = Pause::Idle;
    core.mem_w8(bar + kColumn, kRightColumn);
    return; // the pause menu draws itself once a column of its own is back
  } else {
    wait(core);
  }
  psx::cpu::callGuestNow(core, "options_menu", kPauseDraw);
}

bool OptionsMenu::offersButtonSetup(Core &core) const {
  return waits(core) || (core.mem_r8(kTitleObject) == kMenuState && core.mem_r8(kTitleObject + kStep) == kInputStep &&
                         core.mem_r8(kTitleObject + kRow) == kOptionRow);
}

namespace {

void optionScreen(Core *core) {
  const std::uint32_t link = core->r[31];
  session(*core).optionsMenu.leaveButtonSetup(*core, core->r[kArg0]);
  core->r[31] = link;
}

void pauseOption(Core *core) {
  const std::uint32_t link = core->r[31];
  session(*core).optionsMenu.pauseOption(*core, core->r[kArg0]);
  core->r[31] = link;
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kOptionScreen, "options_menu::optionScreen", optionScreen);
  psx::cpu::installNativeOverride(core, kPauseOption, "options_menu::pauseOption", pauseOption);
}

} // namespace x4::options_menu
