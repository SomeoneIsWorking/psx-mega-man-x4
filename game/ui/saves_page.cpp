#include "saves_page.h"

#include "core.h"
#include "guest_call.h"
#include "menu_text.h"
#include "native_dispatch.h"
#include "player_object.h"

#include "runtime/session.h"

#include <array>
#include <ctime>
#include <string>

namespace x4::saves_page {
namespace {

using save::SavedGame;

constexpr int kArg0 = 4;

// The card menu's two owners, run each frame while the title object is in state 9 and the engine in state 12.
constexpr std::uint32_t kLoadMenu = 0x8001DAD0u;
constexpr std::uint32_t kSaveMenu = 0x800193D8u;
// Two of the save menu's steps, for the way out: the card slot choice left with a cancel, and the return after a save.
constexpr std::uint32_t kLeaveChoice = 0x8001961Cu;
constexpr std::uint32_t kLeaveSaved = 0x8001A860u;
constexpr std::uint8_t kExitChoice = 2;
// The title object's step 0x8001EE08 starts the game in memory (cursor 0) or goes back to the title menu (cursor 2). It
// starts a task, so the title object runs it on the next frame rather than this page.
constexpr std::uint8_t kContinueState = 7;
constexpr std::uint8_t kStartOrReturn = 2;
constexpr std::uint8_t kCursorStart = 0;
constexpr std::uint8_t kCursorReturn = 2;
constexpr std::uint32_t kCursor = 0x80141BDFu;

constexpr std::uint32_t kClearObjects = 0x8002A7D0u;
constexpr std::uint32_t kMenuPictures = 0x8001E980u; // 0: the backdrop's texture
constexpr std::uint32_t kFadeIn = 0x800129A4u;
constexpr std::uint32_t kFadeOut = 0x800129F0u;
constexpr std::uint32_t kFading = 0x80141BDCu;
constexpr std::uint32_t kFadeStep = 8u;
constexpr std::uint32_t kBackdrop = 0x80016124u;
constexpr std::uint32_t kPlaySound = 0x8001540Cu;
constexpr std::uint32_t kMoveSound = 0x0Cu;
constexpr std::uint32_t kConfirmSound = 0x22u;

constexpr std::uint16_t kUpDown = 0x5000u;
constexpr std::uint16_t kDown = 0x4000u;
constexpr std::uint16_t kCross = 0x40u;
constexpr std::uint16_t kTriangle = 0x10u;
constexpr std::uint16_t kBack = 0x810u; // Start, Triangle

void call(Core &core, std::uint32_t entry, std::uint32_t argument) {
  psx::cpu::callGuestNow(core, "saves_page", entry, argument);
}

void sound(Core &core, std::uint32_t id) {
  psx::cpu::callGuestNow(core, "saves_page", kPlaySound, 0u, id, 0u);
}

std::string timeText(std::uint64_t seconds) {
  if (seconds == 0) {
    return {};
  }
  const auto time = static_cast<std::time_t>(seconds);
  std::array<char, 32> text{};
  // The menu font has no colon.
  if (const std::tm *when = std::localtime(&time)) {
    std::strftime(text.data(), text.size(), "%d %b %Y %H.%M", when);
  }
  return text.data();
}

std::string stagesText(const SavedGame &save) {
  const int stages = save.stagesCleared();
  return std::to_string(stages) + (stages == 1 ? " STAGE" : " STAGES");
}

} // namespace

void SavesPage::open(Core &core, std::vector<SavedGame> saves) {
  call(core, kClearObjects, 0u);
  call(core, kMenuPictures, 0u);
  saves_ = std::move(saves);
  row_ = 0;
  failed_ = false;
  step_ = Step::List;
}

void SavesPage::tell(std::string_view words) {
  words_ = words;
  step_ = Step::Told;
}

void SavesPage::moveRow(Core &core, std::uint16_t pressed, std::size_t rows) {
  row_ = (row_ + ((pressed & kDown) != 0 ? 1 : rows - 1)) % rows;
  sound(core, kMoveSound);
}

void SavesPage::loadFrame(Core &core, std::uint32_t title) {
  if (step_ == Step::Closed) {
    open(core, save::allSaves(core));
    free_.reset();
    if (saves_.empty()) {
      tell("NO SAVED GAMES");
    }
    call(core, kFadeIn, kFadeStep);
  } else if (core.mem_r8(kFading) == 0) {
    const std::uint16_t pressed = core.mem_r16(guest::kPadPressedP1);
    if (step_ == Step::Loading || step_ == Step::Leaving) {
      core.mem_w8(kCursor, step_ == Step::Loading ? kCursorStart : kCursorReturn);
      if (step_ == Step::Loading) {
        session(core).titleMenu.forgetPicture();
      }
      step_ = Step::Closed;
      core.mem_w8(title, kContinueState);
      core.mem_w8(title + 1u, kStartOrReturn);
      return;
    }
    if ((pressed & kBack) != 0 || (step_ == Step::Told && (pressed & kCross) != 0)) {
      sound(core, kConfirmSound);
      call(core, kFadeOut, kFadeStep);
      step_ = Step::Leaving;
    } else if ((pressed & kCross) != 0) {
      save::holdInMemory(core, saves_[row_].bytes);
      sound(core, kConfirmSound);
      call(core, kFadeOut, kFadeStep);
      step_ = Step::Loading;
    } else if ((pressed & kUpDown) != 0 && !saves_.empty()) {
      moveRow(core, pressed, saves_.size());
    }
  }
  draw(core, "LOAD GAME");
}

void SavesPage::writeTo(Core &core, int place) {
  const save::FileBytes file = save::cardFile(core).value_or(save::emptyFile());
  failed_ = !save::writePlace(core, file, place);
  // The routine's own message after a refusal.
  call(core, kClearObjects, 0u);
  tell(failed_ ? "COULD NOT SAVE" : "GAME SAVED");
}

void SavesPage::saveInput(Core &core, std::uint32_t engine) {
  const std::uint16_t pressed = core.mem_r16(guest::kPadPressedP1);
  if ((pressed & (kBack | kCross | kUpDown)) == 0) {
    return;
  }
  const std::size_t first = free_ ? 1 : 0;
  if (step_ == Step::Told) {
    if ((pressed & (kBack | kCross)) == 0) {
      return;
    }
    if (words_ == "GAME SAVED") {
      sound(core, kConfirmSound);
      step_ = Step::Closed;
      call(core, kLeaveSaved, engine);
      return;
    }
    sound(core, kConfirmSound);
    step_ = Step::List;
    if (saves_.empty() && !free_) {
      step_ = Step::Leaving;
    }
  } else if (step_ == Step::Replace) {
    if ((pressed & kBack) != 0 || ((pressed & kCross) != 0 && !replace_)) {
      sound(core, kConfirmSound);
      step_ = Step::List;
    } else if ((pressed & kCross) != 0) {
      sound(core, kConfirmSound);
      writeTo(core, saves_[row_ - first].place);
    } else {
      replace_ = !replace_;
      sound(core, kMoveSound);
    }
  } else if ((pressed & kBack) != 0) {
    step_ = Step::Leaving;
  } else if ((pressed & kCross) != 0) {
    sound(core, kConfirmSound);
    if (free_ && row_ == 0) {
      writeTo(core, *free_);
    } else {
      replace_ = false;
      step_ = Step::Replace;
    }
  } else {
    moveRow(core, pressed, saves_.size() + first);
  }
  if (step_ == Step::Leaving) {
    // The choice step reads its cancel from the pad word and plays the sound itself.
    step_ = Step::Closed;
    core.mem_w8(kCursor, kExitChoice);
    core.mem_w16(guest::kPadPressedP1, kTriangle);
    call(core, kLeaveChoice, engine);
    core.mem_w16(guest::kPadPressedP1, pressed);
  }
}

void SavesPage::saveFrame(Core &core, std::uint32_t engine) {
  if (step_ == Step::Closed) {
    open(core, save::cardSaves(core));
    free_ = save::freePlace(core);
    if (saves_.empty() && !free_) {
      tell("NO ROOM LEFT FOR A SAVE");
    }
  } else {
    saveInput(core, engine);
    if (step_ == Step::Closed) {
      call(core, kBackdrop, 0u);
      return;
    }
  }
  draw(core, "SAVE GAME");
}

void SavesPage::draw(Core &core, std::string_view heading) const {
  constexpr int kHeadingY = 16;
  constexpr int kFirstY = 48;
  constexpr int kRowHeight = 18;
  constexpr int kHunterX = 16;
  constexpr int kStagesX = 56;
  constexpr int kTimeX = 128;
  constexpr int kKindX = 272;
  constexpr int kQuestionY = 80;
  constexpr int kNoY = 112;
  constexpr int kYesY = 130;
  constexpr int kHintY = 208;
  constexpr int kChooseX = 88;
  constexpr int kBackX = 184;
  constexpr int kHintGap = 20;
  psx::cpu::callGuestNow(core, "saves_page", kBackdrop);
  menu_text::Text text(core);
  text.heading(kHeadingY, heading);
  if (step_ == Step::Told) {
    text.centred(kQuestionY, words_);
  } else if (step_ == Step::Replace) {
    text.centred(kQuestionY, "REPLACE THIS SAVE?");
    text.centred(kNoY, "NO", !replace_);
    text.centred(kYesY, "YES", replace_);
  } else {
    int y = kFirstY;
    std::size_t row = 0;
    if (free_) {
      text.menu(kHunterX, y, "NEW SAVE", row_ == row);
      ++row;
      y += kRowHeight;
    }
    for (const SavedGame &save : saves_) {
      const bool selected = row_ == row;
      text.menu(kHunterX, y, save.zero() ? "ZERO" : "X", selected);
      text.menu(kStagesX, y, stagesText(save), selected);
      text.menu(
          kTimeX, y, save.kind == SavedGame::Kind::Unsaved ? "NOT SAVED YET" : timeText(save.writtenAt), selected);
      if (save.kind == SavedGame::Kind::Autosave) {
        text.menu(kKindX, y, "AUTO", selected);
      }
      ++row;
      y += kRowHeight;
    }
  }
  text.button(kChooseX, kHintY, menu_text::Button::Cross);
  text.menu(kChooseX + kHintGap, kHintY, "CHOOSE", false);
  text.button(kBackX, kHintY, menu_text::Button::Triangle);
  text.menu(kBackX + kHintGap, kHintY, "BACK", false);
  text.finish();
}

namespace {

void loadMenu(Core *core) {
  const std::uint32_t link = core->r[31];
  session(*core).savesPage.loadFrame(*core, core->r[kArg0]);
  core->r[31] = link;
}

void saveMenu(Core *core) {
  const std::uint32_t link = core->r[31];
  session(*core).savesPage.saveFrame(*core, core->r[kArg0]);
  core->r[31] = link;
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kLoadMenu, "saves_page::loadMenu", loadMenu);
  psx::cpu::installNativeOverride(core, kSaveMenu, "saves_page::saveMenu", saveMenu);
}

} // namespace x4::saves_page
