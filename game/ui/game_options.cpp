// SPDX-License-Identifier: AGPL-3.0-or-later
// derived from external/mmx4
#include "game_options.h"

#include "config.h"
#include "config_var.h"
#include "core.h"
#include "guest_call.h"

#include <lucent/log.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace x4::game_options {
namespace {

// The game's table of the pad bit that gives each action, read by 0x80035FC4: four directions, then the seven actions
// of its button configuration, here on their retail buttons.
constexpr std::uint32_t kFirstAction = 0x800EE430u + 4u * 2u;
constexpr std::array<std::uint16_t, 7> kRetailButtons{0x80u, 0x10u, 0x02u, 0x40u, 0x20u, 0x08u, 0x04u};

constexpr std::uint32_t kStereo = 0x80171EA9u; // 1 stereo; the music follows a change by itself
constexpr std::uint32_t kSetOutput = 0x800153D4u;
constexpr long kMono = 1;

// The last save made or loaded, 0xFF first at boot. Retail writes the speakers there and never reads them back.
constexpr std::uint32_t kCurrentData = 0x800F1D90u;
constexpr std::uint8_t kNoData = 0xFFu;
constexpr std::uint32_t kSavedStereo = kCurrentData + 0x28u;

psx::config::Var<long> cvSpeakers("PSXPORT_X4_SPEAKERS", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{cvSpeakers};

constexpr std::array<const char *, 2> kSpeakers{"Stereo", "Mono"};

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

// A save from before the port had controls of its own can hold other buttons.
void keepRetailButtons(Core &core) {
  for (std::size_t i = 0; i < kRetailButtons.size(); ++i) {
    const std::uint32_t at = kFirstAction + static_cast<std::uint32_t>(i) * 2u;
    if (core.mem_r16(at) != kRetailButtons.at(i)) {
      core.mem_w16(at, kRetailButtons.at(i));
    }
  }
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
  keepRetailButtons(core);
}

} // namespace x4::game_options
