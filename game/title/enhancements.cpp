#include "enhancements.h"

#include "enhancement_gate.h"
#include "game_options.h"
#include "infinite_lives.h"
#include "options_menu.h"

#include <array>

namespace x4 {

// User preferences, so they persist in the settings file.
namespace {

psx::config::Var<bool> cv_widescreen("PSXPORT_X4_WIDESCREEN", true, psx::config::kSaved);

psx::config::Var<long> cv_coop("PSXPORT_X4_COOP", 0, psx::config::kSaved);

psx::config::Var<bool> cv_fastwait("PSXPORT_X4_FASTWAIT", true, psx::config::kSaved);

psx::config::Var<bool> cv_skip("PSXPORT_X4_SKIP", true, psx::config::kSaved);
psx::config::Var<bool> cv_autosave("PSXPORT_X4_AUTOSAVE", true, psx::config::kSaved);
psx::config::Var<long> cv_fast_fades("PSXPORT_X4_FAST_FADES", 1, psx::config::kSaved);
psx::config::Var<long> cv_fast_doors("PSXPORT_X4_FAST_DOORS", 1, psx::config::kSaved);
psx::config::Var<long> cv_calm_webs("PSXPORT_X4_CALM_WEBS", 1, psx::config::kSaved);
psx::config::Var<long> cv_auto_charge("PSXPORT_X4_AUTO_CHARGE", 0, psx::config::kSaved);
psx::config::Var<long> cv_quiet_charge("PSXPORT_X4_QUIET_CHARGE", 0, psx::config::kSaved);
psx::config::Var<long> cv_void_out("PSXPORT_X4_VOID_OUT", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{cv_widescreen,
                                              cv_coop,
                                              cv_fastwait,
                                              cv_skip,
                                              cv_autosave,
                                              cv_fast_fades,
                                              cv_fast_doors,
                                              cv_calm_webs,
                                              cv_auto_charge,
                                              cv_quiet_charge,
                                              cv_void_out};

constexpr psx::config::SteppedRange kSwitch{.min = 0, .max = 1, .step = 1};
const std::array<const char *, 2> kSwitchLabels{"Off", "On"};
const std::array<const char *, 3> kAutoChargeLabels{"Off", "X-Buster", "All weapons"};
const std::array<psx::game::TitleIntSetting, 10> kTitleIntSettings{{
    {.id = "coop",
     .label = "Co-op (Start on pad 2)",
     .unit = "",
     .var = &cv_coop,
     .range = kSwitch,
     .labels = kSwitchLabels},
    psx::game::infiniteLivesSetting(),
    {.id = "void-out",
     .label = "Pits and spikes void out",
     .unit = "",
     .var = &cv_void_out,
     .range = kSwitch,
     .labels = kSwitchLabels},
    {.id = "auto-charge",
     .label = "X always charges",
     .unit = "",
     .var = &cv_auto_charge,
     .range = {.min = 0, .max = 2, .step = 1},
     .labels = kAutoChargeLabels},
    {.id = "quiet-charge",
     .label = "Silence the full charge",
     .unit = "",
     .var = &cv_quiet_charge,
     .range = kSwitch,
     .labels = kSwitchLabels},
    {.id = "fast-fades",
     .label = "Faster menu fades",
     .unit = "",
     .var = &cv_fast_fades,
     .range = kSwitch,
     .labels = kSwitchLabels},
    {.id = "fast-doors",
     .label = "Faster doors",
     .unit = "",
     .var = &cv_fast_doors,
     .range = kSwitch,
     .labels = kSwitchLabels},
    {.id = "calm-webs",
     .label = "Calmer web flicker",
     .unit = "",
     .var = &cv_calm_webs,
     .range = kSwitch,
     .labels = kSwitchLabels},
    game_options::speakersSetting(),
    options_menu::buttonSetupRow(),
}};

} // namespace

psx::config::Var<bool> &widescreenCvar() {
  return cv_widescreen;
}

psx::config::Var<long> &coopCvar() {
  return cv_coop;
}

psx::config::Var<bool> &fastWaitCvar() {
  return cv_fastwait;
}

psx::config::Var<bool> &skipCvar() {
  return cv_skip;
}

psx::config::Var<bool> &autosaveCvar() {
  return cv_autosave;
}

psx::config::Var<long> &fastFadesCvar() {
  return cv_fast_fades;
}

psx::config::Var<long> &fastDoorsCvar() {
  return cv_fast_doors;
}

psx::config::Var<long> &calmWebsCvar() {
  return cv_calm_webs;
}

psx::config::Var<long> &autoChargeCvar() {
  return cv_auto_charge;
}

psx::config::Var<long> &quietChargeCvar() {
  return cv_quiet_charge;
}

psx::config::Var<long> &voidOutCvar() {
  return cv_void_out;
}

AutoCharge autoCharge() {
  return static_cast<AutoCharge>(psx::config::enh_int(cv_auto_charge));
}

bool enhancementOn(psx::config::Var<long> &knob) {
  return psx::config::enh_int(knob) != 0;
}

bool coopOn() {
  return enhancementOn(cv_coop);
}

std::span<const psx::game::TitleIntSetting> titleIntSettings() {
  return kTitleIntSettings;
}

} // namespace x4
