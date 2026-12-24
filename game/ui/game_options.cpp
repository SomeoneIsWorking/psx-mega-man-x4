// SPDX-License-Identifier: AGPL-3.0-or-later
// derived from external/mmx4
#include "game_options.h"

#include "config.h"
#include "config_var.h"
#include "core.h"
#include "guest_call.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace x4::game_options {
namespace {

// The game's table of the pad bit that gives each action, read by 0x80035FC4: four directions, then the seven actions
// the button configuration sets, on Square, Triangle, R2, Cross, Circle, R1 and L1 in retail.
constexpr std::uint32_t kButtonMap = 0x800EE430u;
constexpr std::uint32_t kFirstAction = kButtonMap + 4u * 2u;
constexpr std::size_t kActions = 7;
using Buttons = std::array<std::uint16_t, kActions>;
constexpr Buttons kRetailButtons{0x80u, 0x10u, 0x02u, 0x40u, 0x20u, 0x08u, 0x04u};
// The buttons it offers, L2 to Square by their pad bits; a stored digit is the place here, from 1.
constexpr std::array<std::uint16_t, 8> kPadButtons{0x01u, 0x02u, 0x04u, 0x08u, 0x10u, 0x20u, 0x40u, 0x80u};
constexpr long kDigit = 10;

// Nonzero while the button configuration is up.
constexpr std::uint32_t kConfigStep = 0x8013B7D0u;

constexpr std::uint32_t kStereo = 0x80171EA9u; // 1 stereo; the music follows a change by itself
constexpr std::uint32_t kSetOutput = 0x800153D4u;
constexpr long kMono = 1;

// The last save made or loaded, 0xFF first at boot. Retail writes the speakers there and never reads them back.
constexpr std::uint32_t kCurrentData = 0x800F1D90u;
constexpr std::uint8_t kNoData = 0xFFu;
constexpr std::uint32_t kSavedStereo = kCurrentData + 0x28u;

psx::config::Var<long> cvSpeakers("PSXPORT_X4_SPEAKERS", 0, psx::config::kSaved);
// One digit an action, 0 while the player has never set one.
psx::config::Var<long> cvButtons("PSXPORT_X4_BUTTONS", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{cvSpeakers, cvButtons};

constexpr std::array<const char *, 2> kSpeakers{"Stereo", "Mono"};

// The digits of `buttons`, or nothing when a button is unknown or given twice.
std::optional<long> digitsOf(const Buttons &buttons) {
  long digits = 0;
  std::uint32_t seen = 0;
  for (const std::uint16_t button : buttons) {
    const auto *const at = std::ranges::find(kPadButtons, button);
    if (at == kPadButtons.end() || (seen & button) != 0) {
      return std::nullopt;
    }
    seen |= button;
    digits = digits * kDigit + static_cast<long>(at - kPadButtons.begin()) + 1;
  }
  return digits;
}

std::optional<Buttons> buttonsOf(long digits) {
  Buttons buttons{};
  for (std::size_t i = kActions; i-- > 0; digits /= kDigit) {
    const long digit = digits % kDigit;
    if (digit < 1 || digit > static_cast<long>(kPadButtons.size())) {
      return std::nullopt;
    }
    buttons.at(i) = kPadButtons.at(static_cast<std::size_t>(digit - 1));
  }
  return digits == 0 && digitsOf(buttons) ? std::optional(buttons) : std::nullopt;
}

void keep(psx::config::Var<long> &var, long value) {
  var.set(value, psx::config::Layer::Value);
  psx::config::save_settings();
}

void followSpeakers(Core &core) {
  if (cvSpeakers.layer() == psx::config::Layer::Default && core.mem_r8(kCurrentData) != kNoData &&
      core.mem_r8(kSavedStereo) == 0) {
    lucent::info("x4-options", "speakers: Mono taken from the save");
    keep(cvSpeakers, kMono);
  }
  const std::uint8_t wanted = cvSpeakers.get() == kMono ? 0 : 1;
  if (core.mem_r8(kStereo) == wanted) {
    return;
  }
  core.mem_w8(kStereo, wanted);
  const R3000 resume = core;
  psx::cpu::callGuestNow(core, "game_options", kSetOutput, std::uint32_t{wanted});
  static_cast<R3000 &>(core) = resume;
  lucent::info("x4-options", "speakers: {}", kSpeakers.at(wanted == 0 ? 1 : 0));
}

void followButtons(Core &core) {
  Buttons held{};
  for (std::size_t i = 0; i < kActions; ++i) {
    held.at(i) = core.mem_r16(kFirstAction + static_cast<std::uint32_t>(i) * 2u);
  }
  const std::optional<long> digits = digitsOf(held);
  const std::optional<Buttons> chosen = buttonsOf(cvButtons.get());
  if (!digits || held == chosen.value_or(kRetailButtons)) {
    return;
  }
  // The player sets them, or has them in a save from before the settings file held them.
  if (!chosen || core.mem_r8(kConfigStep) != 0) {
    keep(cvButtons, *digits);
    lucent::info("x4-options", "buttons: {} kept", *digits);
    return;
  }
  for (std::size_t i = 0; i < kActions; ++i) {
    core.mem_w16(kFirstAction + static_cast<std::uint32_t>(i) * 2u, chosen->at(i));
  }
  lucent::info("x4-options", "buttons: {} -> {}", *digits, cvButtons.get());
}

} // namespace

psx::game::TitleIntSetting speakersSetting() {
  return {.id = "speakers",
          .label = "Speakers",
          .unit = "",
          .var = &cvSpeakers,
          .range = {.min = 0, .max = kMono, .step = 1},
          .labels = kSpeakers};
}

void onFieldStart(Core &core) {
  followSpeakers(core);
  followButtons(core);
}

} // namespace x4::game_options
