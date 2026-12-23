#pragma once

#include "config_var.h"
#include "title_settings.h"

#include <cstdint>
#include <span>

namespace x4 {

// pc_enh knobs; read them through psx::config::enh so comparison runs suppress them.
psx::config::Var<bool> &widescreenCvar(); // PSXPORT_X4_WIDESCREEN
psx::config::Var<long> &coopCvar();       // PSXPORT_X4_COOP: 0 off, 1 on
psx::config::Var<bool> &fastWaitCvar();   // PSXPORT_X4_FASTWAIT
psx::config::Var<bool> &skipCvar();       // PSXPORT_X4_SKIP
psx::config::Var<bool> &autosaveCvar();   // PSXPORT_X4_AUTOSAVE

psx::config::Var<long> &fastFadesCvar();   // PSXPORT_X4_FAST_FADES: 0 off, 1 on
psx::config::Var<long> &fastDoorsCvar();   // PSXPORT_X4_FAST_DOORS: 0 off, 1 on
psx::config::Var<long> &calmWebsCvar();    // PSXPORT_X4_CALM_WEBS: 0 off, 1 on
psx::config::Var<long> &autoChargeCvar();  // PSXPORT_X4_AUTO_CHARGE: AutoCharge
psx::config::Var<long> &quietChargeCvar(); // PSXPORT_X4_QUIET_CHARGE: 0 off, 1 on

// PSXPORT_X4_VOID_OUT: 0 off, 1 on
psx::config::Var<long> &voidOutCvar();

// What X charges by himself.
enum class AutoCharge : std::uint8_t { Off, Buster, AllWeapons };
AutoCharge autoCharge();
// Whether a 0/1 knob is on, through psx::config::enh_int.
bool enhancementOn(psx::config::Var<long> &knob);

// Whether co-op is on, through psx::config::enh_int.
bool coopOn();

// The settings menu's Enhancements rows.
std::span<const psx::game::TitleIntSetting> titleIntSettings();

} // namespace x4
