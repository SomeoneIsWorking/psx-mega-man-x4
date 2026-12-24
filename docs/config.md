# Config — THIS port's own knob registry

This file exists because the framework's instruction "register every enhancement name in
`docs/config.md`" resolves to `external/psxport/docs/config.md`, **which is inside a submodule a game
repo may not edit.** So the game-local half lives here.

The framework's knobs, the ladder's implementation and the whole `cfg_*` / CVar API are documented in
`external/psxport/docs/config.md` and `runtime/psx/config/config_var.h` and are **not restated here**.

## The ladder, quoted from `runtime/psx/config/config_var.h`

```
    Default   what the framework compiled in
  < Value     the persisted choice (the player's user-data settings.ini, or PSXPORT_SETTINGS)
  < Override  a launch argument — the PSXPORT_* environment variable. Never persisted.
  < Runtime   a REPL / debug-server command. This run only. Never persisted.
```

A higher layer wins. `Layer` is DERIVED from which slots are set rather than stored, so the
introspection dump can show every layer of a knob at once. Runtime sits above Override because it is
a human action at a live console after launch, later and more specific than the process environment.

## This port's knobs

| knob | kind | default | persistable | C++ object | read path |
|---|---|---|---|---|---|
| `PSXPORT_X4_DISC` | path (port fact, not a CVar) | — | — | `kTitleIdentity.discEnvVar` (`game/runtime/catalog.cpp`) | `tools/resolve_disc.py` host-side; the framework's disc resolver guest-side |
| `PSXPORT_CARD` | path (port fact, not a CVar) | `card.mcr` in the title's user-data directory (`~/.config/megamanx4/`) | — | psxport `Memcard::resolvePath` | the framework's memory-card backend |
| `PSXPORT_X4_WIDESCREEN` | Bool | `true` | yes | `x4::widescreenCvar()` | `psx::config::enh(widescreenCvar())` in game/widescreen/widescreen_controller.cpp |
| `PSXPORT_X4_COOP` | Int (0 off, 1 on) | `0` | yes | `x4::coopOn()` (`enh_int`) | `x4::coop::Coop` (`game/coop/`): pad 2 Start joins and leaves player 2; `x4::Runtime::padPorts` gives two ports; the settings menu row "Co-op (Start on pad 2)" (`x4::titleIntSettings`) |
| `PSXPORT_X4_FAST_FADES` | Int (0 off, 1 on) | `1` | yes | `x4::fastFadesCvar()` (`enh_int`) | game/frame/quick_transitions.cpp (the menus' fades run four times retail's step) |
| `PSXPORT_X4_FAST_DOORS` | Int (0 off, 1 on) | `1` | yes | `x4::fastDoorsCvar()` (`enh_int`) | game/frame/quick_transitions.cpp (a door opens, is walked and closes at three times retail's pace) |
| `PSXPORT_X4_CALM_WEBS` | Int (0 off, 1 on) | `1` | yes | `x4::calmWebsCvar()` (`enh_int`) | game/render/web_flicker.cpp (drawn frame only) |
| `PSXPORT_X4_AUTO_CHARGE` | Int (0 off, 1 X-Buster, 2 all weapons) | `0` | yes | `x4::autoCharge()` (`enh_int`) | game/player/auto_charge.cpp |
| `PSXPORT_X4_QUIET_CHARGE` | Int (0 off, 1 on) | `0` | yes | `x4::quietChargeCvar()` (`enh_int`) | game/player/auto_charge.cpp (stops the charge sound once full) |
| `PSXPORT_X4_SPEAKERS` | Int (0 stereo, 1 mono) | `0` | yes | `game_options::speakersSetting()` | game/ui/game_options.cpp (written to the game's own setting before each frame) |
| `PSXPORT_X4_BUTTONS` | Int (seven digits, 0 never set) | `0` | yes | game/ui/game_options.cpp | the button of each action in the game's order, 1 to 8 for L2, R2, L1, R1, Triangle, Circle, Cross, Square; written to the game's button map before each frame |
| `PSXPORT_X4_BUTTON_SETUP` | Int | `0` | no | `options_menu::buttonSetupRow()` | game/ui/options_menu.cpp (the press on the menu's Button setup row; no setting) |
| `PSXPORT_X4_VOID_OUT` | Int (0 off, 1 on) | `0` | yes | `x4::voidOutCvar()` (`enh_int`) | game/player/void_out.cpp |
| `PSXPORT_X4_SKIP` | Bool | `true` | yes | `x4::skipCvar()` | `psx::config::enh(skipCvar())` in game/input/sequence_skip_overrides.cpp (Start held pages through any dialogue; Start on the weapon get or the boss presentation enters its closing fade) |
| `PSXPORT_X4_AUTOSAVE` | Bool | `true` | yes | `x4::autosaveCvar()` | `psx::config::enh(autosaveCvar())` in game/save/stage_autosave.cpp (the stage-clear save prompt answered by the retail save routine into host copies; the title opens on CONTINUE, which loads the newest copy) |
| `PSXPORT_X4_FASTWAIT` | Bool | `true` | yes | `x4::fastWaitCvar()` | `psx::config::enh(fastWaitCvar())` in game/media/fast_wait.cpp (loading-coroutine conversion) |

## Title render policy: synthetic 60fps is not a player option

X4 (`SLUS_005.61`) presents on psxport's record path (`docs/presentation.md`) and takes no synthetic
interpolated frames. The retail title already owns the target cadence, and the guest's own GP0 work is
the picture. `x4::Runtime::interpolates()` is false, and the shared menu and settings loader/saver
consume that answer.

The menu therefore offers no 60fps interpolation, and this repository's settings file carries no
`fps60` key.

The no-argument policy is therefore unambiguous. `PSXPORT_X4_WIDESCREEN` is the product default and only
switches the enhancement off: when it is on, the player's Aspect Ratio row (`Mods::aspect`, the `aspect=`
settings key) chooses 4:3, 16:9, 21:9 or Auto (`x4::WidescreenPolicy::presentationAspect`). The tracked
`tools/shipping_settings.ini` seeds tool runs with `aspect=1`; a comparison or recordcheck run passes its own
settings file with `aspect=0` (`docs/issues/0024`).

## Native-override differential checks

Native functions compare against their authenticated original guest bodies through psxport's scoped
Lightrec original-call API. Diagnostic controls exercise the same runtime dispatcher; there is no
generated implementation or static selector in the product.

`PSXPORT_X4_DISC` is spelled identically in exactly three places and they must not diverge:
`.env.example`, `kTitleIdentity.discEnvVar` in `game/runtime/catalog.cpp`, and `tools/resolve_disc.py`'s `ENV_KEY`.
The launcher imports that key and publishes an explicit disc argument into the environment used by
both executable extraction and the running CD backend. A command-line disc therefore takes precedence
over an existing title or generic disc setting for the whole session, including relative paths and
paths containing spaces. Without an argument, environment, `.env`, and drop-in resolution are preserved.

The three enhancement knobs are `persistable = true` deliberately: they are USER PREFERENCES, which is
the class the Value layer exists for (cf. the framework's `cv_fps60`, whose Value layer is the `fps60=`
line the overlay writes).

## Comparison-run suppression

Every read of an enhancement knob calls `psx::config::enh(<knob>)`, never `.get()`. That framework
function owns `PSXPORT_DIAGNOSTIC_RUN=product|compare-candidate|compare-reference`: either comparison
role returns false with a per-knob Lucent warning, product mode honours the resolved knob.

Each knob is registered in `docs/behavior-map.md` as `class: pc_enh` / `affect: full` with a `guard`
citing that suppression; `tools/behavior.py check` fails an `affect: full` entry whose guard does not.

Judge knobs on the exit `[cfg] env audit AT EXIT` line, never the startup audit: the startup audit runs
before late subsystems have read anything.
