#include "options_page.h"

#include "core.h"
#include "enhancements.h"
#include "game.h"
#include "guest_call.h"
#include "menu_text.h"
#include "native_dispatch.h"
#include "player_object.h"
#include "resumable_guest_call.h"
#include "title_settings.h"

#include "runtime/session.h"

#include <span>
#include <string>
#include <string_view>

namespace x4::options_page {
namespace {

constexpr int kArg0 = 4;

// The button configuration, run each frame between the pause menu's fades ($a0 = the pause object; step +6 is 2 while
// it runs and 3 once it closed). Its own step is 0 until its first frame set it up; the title menu's option screen
// runs it too, with the flag set.
constexpr std::uint32_t kButtonConfig = 0x8002A41Cu;
constexpr std::uint32_t kMenuStep = 6u;
constexpr std::uint8_t kStepRuns = 2;
constexpr std::uint8_t kStepClosed = 3;
constexpr std::uint32_t kConfigStep = 0x8013B7D0u;
constexpr std::uint32_t kFromTitle = 0x80141BE0u;

// (0) puts the menus' palette in VRAM, as the button configuration's first frame does; the pause menu puts its own
// back.
constexpr std::uint32_t kMenuPalette = 0x8001E980u;
constexpr std::uint32_t kFadeIn = 0x800129A4u;
constexpr std::uint32_t kFadeOut = 0x800129F0u;
constexpr std::uint32_t kFading = 0x80141BDCu;
constexpr std::uint32_t kFadeStep = 8u;
constexpr std::uint32_t kBackdrop = 0x80016124u;
constexpr std::uint32_t kPlaySound = 0x8001540Cu;
constexpr std::uint32_t kMoveSound = 0x0Cu;
constexpr std::uint32_t kConfirmSound = 0x22u;

constexpr std::uint16_t kUp = 0x1000u;
constexpr std::uint16_t kRight = 0x2000u;
constexpr std::uint16_t kDown = 0x4000u;
constexpr std::uint16_t kLeft = 0x8000u;
constexpr std::uint16_t kCross = 0x40u;
constexpr std::uint16_t kBack = 0x810u; // Start, Triangle

// The rows past the settings.
constexpr std::string_view kButtonsLabel = "BUTTON CONFIG";
constexpr std::string_view kExitLabel = "EXIT";

std::size_t rowCount() {
  return titleIntSettings().size() + 2;
}

void sound(Core &core, std::uint32_t id) {
  psx::cpu::callGuestNow(core, "options_page", kPlaySound, 0u, id, 0u);
}

// A setting's name without the remark the settings menu gives in brackets.
std::string_view nameOf(const psx::game::TitleIntSetting &setting) {
  const std::string_view label = setting.label;
  return label.substr(0, label.find(" ("));
}

} // namespace

void OptionsPage::input(Core &core) {
  const std::uint16_t pressed = core.mem_r16(guest::kPadPressedP1);
  const std::span<const psx::game::TitleIntSetting> settings = titleIntSettings();
  const std::size_t rows = rowCount();
  const auto leave = [&](Leaving leaving) {
    leaving_ = leaving;
    sound(core, kConfirmSound);
    psx::cpu::callGuestNow(core, "options_page", kFadeOut, kFadeStep);
  };
  if ((pressed & kBack) != 0) {
    leave(Leaving::ToMenu);
  } else if ((pressed & (kUp | kDown)) != 0) {
    row_ = (row_ + ((pressed & kDown) != 0 ? 1 : rows - 1)) % rows;
    sound(core, kMoveSound);
  } else if (row_ < settings.size()) {
    if ((pressed & (kLeft | kRight | kCross)) == 0) {
      return;
    }
    const psx::game::TitleIntSetting &setting = settings[row_];
    if ((pressed & kLeft) != 0) {
      const long value = setting.range.clamp(setting.var->get());
      const long step = setting.range.step;
      setting.var->set(value > setting.range.min ? value - step : setting.range.max, psx::config::Layer::Value);
    } else {
      setting.cycle();
    }
    core.game->mods.save();
    sound(core, kConfirmSound);
  } else if ((pressed & kCross) != 0) {
    leave(row_ == settings.size() ? Leaving::ToButtons : Leaving::ToMenu);
  }
}

void OptionsPage::draw(Core &core) const {
  psx::cpu::callGuestNow(core, "options_page", kBackdrop);
  constexpr std::string_view kHeading = "OPTIONS";
  constexpr int kHeadingY = 16;
  constexpr int kNameX = 24;
  constexpr int kValueX = 216;
  constexpr int kFirstY = 48;
  constexpr int kRowHeight = 20;
  menu_text::Text text(core);
  text.heading(kHeadingY, kHeading);
  int y = kFirstY;
  std::size_t row = 0;
  for (const psx::game::TitleIntSetting &setting : titleIntSettings()) {
    text.menu(kNameX, y, nameOf(setting), row == row_);
    text.menu(kValueX, y, setting.text(), row == row_);
    ++row;
    y += kRowHeight;
  }
  for (const std::string_view label : {kButtonsLabel, kExitLabel}) {
    text.menu(kNameX, y, label, row == row_);
    ++row;
    y += kRowHeight;
  }
  text.finish();
}

bool OptionsPage::frame(Core &core, std::uint32_t bar) {
  if (core.mem_r8(kFromTitle) != 0 || core.mem_r8(kConfigStep) != 0) {
    return true;
  }
  if (!shown_) {
    shown_ = true;
    leaving_ = Leaving::No;
    psx::cpu::callGuestNow(core, "options_page", kMenuPalette, 0u);
    psx::cpu::callGuestNow(core, "options_page", kFadeIn, kFadeStep);
  } else if (core.mem_r8(kFading) == 0) {
    if (leaving_ != Leaving::No) {
      shown_ = false;
      if (leaving_ == Leaving::ToButtons) {
        return true;
      }
      row_ = 0;
      core.mem_w8(bar + kMenuStep, kStepClosed);
      return false;
    }
    input(core);
  }
  draw(core);
  return false;
}

namespace {

void buttonConfig(Core *core) {
  const std::uint32_t bar = core->r[kArg0];
  const std::uint32_t link = core->r[31];
  if (session(*core).optionsPage.frame(*core, bar)) {
    core->r[kArg0] = bar;
    psx::cpu::callOriginalResumingToReturn(*core, "options_page::buttonConfig original", kButtonConfig, link);
    // The configuration closes back onto the page.
    if (core->mem_r8(kFromTitle) == 0 && core->mem_r8(kConfigStep) == 0) {
      core->mem_w8(bar + kMenuStep, kStepRuns);
    }
  }
  core->r[31] = link;
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kButtonConfig, "options_page::buttonConfig", buttonConfig);
}

} // namespace x4::options_page
