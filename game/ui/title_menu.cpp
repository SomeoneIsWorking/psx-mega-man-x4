#include "title_menu.h"

#include "core.h"
#include "guest_call.h"
#include "menu_text.h"
#include "native_dispatch.h"
#include "player_object.h"
#include "resumable_guest_call.h"

#include "runtime/session.h"

#include <algorithm>
#include <array>

namespace x4::title_menu {
namespace {

constexpr int kArg0 = 4;

// The title object's menu state: +1 the step, +2 the row. Its frame, its input step (up, down, choose) and the step
// that acts on the row once the picture is black.
constexpr std::uint32_t kMenuFrame = 0x8001D77Cu;
constexpr std::uint32_t kMenuInput = 0x8001D8DCu;
constexpr std::uint32_t kMenuChosen = 0x8001D9D0u;
constexpr std::uint32_t kRow = 2u;
constexpr std::uint8_t kCardMenuState = 9; // 0x8001DAD0, the list of saves here

// The step of one title picture ($a0), run before the pictures are drawn: +2 which one, +3 whether it shows, +0xE the
// height. The highlight is drawn over the row the title object holds.
constexpr std::uint32_t kPictureStep = 0x800CB708u;
constexpr std::uint32_t kWhich = 2u;
constexpr std::uint32_t kShown = 3u;
constexpr std::uint32_t kHeight = 0xEu;
constexpr std::uint8_t kPressStartPicture = 0x05;
constexpr std::uint8_t kOptionPicture = 0x0E;
constexpr std::uint8_t kHighlightPicture = 0x0F;
constexpr std::uint32_t kTitleRow = 0x80173C72u;
constexpr std::uint8_t kOptionRow = 2;
constexpr std::uint16_t kOptionY = 0xB0; // one row under the retail 0xA0

constexpr std::uint32_t kFading = 0x80141BDCu;
constexpr std::uint32_t kPlaySound = 0x8001540Cu;
constexpr std::uint32_t kMoveSound = 0x0Cu;
constexpr std::uint16_t kUp = 0x1000u;
constexpr std::uint16_t kDown = 0x4000u;

// The rows from the top: GAME START, CONTINUE, LOAD GAME, OPTION, by the values the guest's steps know; 3 is ours.
constexpr std::uint8_t kStartRow = 0;
constexpr std::uint8_t kLoadRow = 3;
constexpr std::array<std::uint8_t, 4> kRows{kStartRow, 1, kLoadRow, 2};

void menuInput(Core *core) {
  Core &c = *core;
  const std::uint32_t title = c.r[kArg0];
  const std::uint32_t link = c.r[31];
  const std::uint16_t pressed = c.mem_r16(guest::kPadPressedP1);
  if (session(c).optionsMenu.titleInput(c, title)) {
    c.r[31] = link;
    return;
  }
  if (!session(c).titleMenu.hasRow() || c.mem_r8(kFading) != 0 || (pressed & (kUp | kDown)) == 0) {
    psx::cpu::callOriginalResumingToReturn(c, "title_menu::menuInput original", kMenuInput, link);
    return;
  }
  const auto at = std::ranges::find(kRows, c.mem_r8(title + kRow));
  const auto row = static_cast<std::size_t>(at - kRows.begin());
  c.mem_w8(title + kRow, kRows[(row + ((pressed & kDown) != 0 ? 1 : kRows.size() - 1)) % kRows.size()]);
  psx::cpu::callGuestNow(c, "title_menu::menuInput", kPlaySound, 0u, kMoveSound, 0u);
  c.r[31] = link;
}

// OPTION is only taken for the button configuration, from the port's menu. GAME START never returns: the guest opens
// the next task and closes this one, so its turn ends inside the original.
void menuChosen(Core *core) {
  Core &c = *core;
  const std::uint32_t title = c.r[kArg0];
  const std::uint8_t row = c.mem_r8(title + kRow);
  if (c.mem_r8(kFading) == 0 && row != kStartRow) {
    session(c).titleMenu.keepPicture(c);
  }
  if (row != kLoadRow && row != kOptionRow) {
    psx::cpu::callOriginalOrPropagate(c, kMenuChosen);
    return;
  }
  if (c.mem_r8(kFading) != 0) {
    return;
  }
  if (row == kLoadRow) {
    c.mem_w32(title, kCardMenuState);
    return;
  }
  const std::uint32_t link = c.r[31];
  options_menu::OptionsMenu::enterButtonSetup(c, title);
  c.r[31] = link;
}

// OPTION makes room for LOAD GAME, and the line that names the buttons under the rows goes.
void pictureStep(Core *core) {
  Core &c = *core;
  const std::uint32_t picture = c.r[kArg0];
  psx::cpu::callOriginalResumingToReturn(c, "title_menu::pictureStep original", kPictureStep, c.r[31]);
  const std::uint8_t which = c.mem_r8(picture + kWhich);
  if (which == kPressStartPicture) {
    c.mem_w8(picture + kShown, 0);
  }
  if (!session(c).titleMenu.hasRow()) {
    return;
  }
  const std::uint8_t row = c.mem_r8(kTitleRow);
  if (which == kOptionPicture || (which == kHighlightPicture && row == kOptionRow)) {
    c.mem_w16(picture + kHeight, kOptionY);
  } else if (which == kHighlightPicture && row == kLoadRow) {
    c.mem_w8(picture + kShown, 0); // our row lights itself
  }
}

void menuFrame(Core *core) {
  Core &c = *core;
  const std::uint32_t title = c.r[kArg0];
  if (!psx::cpu::callOriginalOrPropagate(c, kMenuFrame) || !session(c).titleMenu.hasRow()) {
    return;
  }
  constexpr int kRowX = 113;
  constexpr int kRowY = 152;
  menu_text::Text text(c, menu_text::Text::Room::PastLayers);
  text.titleRow(kRowX, kRowY, "LOAD GAME", c.mem_r8(title + kRow) == kLoadRow);
  text.finish();
}

} // namespace

void TitleMenu::keepPicture(Core &core) {
  auto &bytes = picture_.emplace();
  for (std::uint32_t at = 0; at < bytes.size(); ++at) {
    bytes[at] = core.mem_r8(kLayers + at);
  }
}

void TitleMenu::restorePicture(Core &core) {
  if (!picture_) {
    return;
  }
  for (std::uint32_t at = 0; at < picture_->size(); ++at) {
    core.mem_w8(kLayers + at, (*picture_)[at]);
  }
  constexpr std::uint32_t kRefill = 0x4Cu; // the layer's tiles are read from the map again
  for (std::uint32_t layer = 0; layer < kLayerCount; ++layer) {
    core.mem_w8(kLayers + layer * kLayerBytes + kRefill, 1);
  }
  picture_.reset();
}

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kMenuFrame, "title_menu::menuFrame", menuFrame);
  psx::cpu::installNativeOverride(core, kPictureStep, "title_menu::pictureStep", pictureStep);
  psx::cpu::installNativeOverride(core, kMenuInput, "title_menu::menuInput", menuInput);
  psx::cpu::installNativeOverride(core, kMenuChosen, "title_menu::menuChosen", menuChosen);
}

} // namespace x4::title_menu
