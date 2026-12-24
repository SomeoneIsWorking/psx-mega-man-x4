# Features — Mega Man X4

Title hops only. Each row is where X4 joins a psxport feature hop (`psxport F-X.n`); a feature with
no row runs on the framework alone.

## F-BOOT

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-BOOT.1 | `game/runtime/catalog.cpp:createCatalog` — `SLUS_005.61` identity, `PSXPORT_X4_DISC`, and one `x4::Runtime` |
| 2 | psxport F-BOOT.5 | `game/runtime/runtime.cpp:x4::Runtime::startProgram` — crt0 (`kCrt0`), then `frame::bootPrefix`, the measured prefix of guest main `0x80012024` |
| 3 | psxport F-BOOT.6 | `game/runtime/runtime.cpp:x4::Runtime::registerOverrides` — binds `StockVSync` (`0x800E4DB0`, counter `0x8011DC50`; `vsync::serveVSync` owns the entry and answers VSync(<0) through it), `StockDmaCallbacks` (`0x8011DC5C`), `StockLibcd` and the BIOS task service, then every native override |
| 4 | psxport F-BOOT.6 | `game/runtime/session.h:x4::Session` — per-Core BIOS tasks, fast-wait, movie cleanup, music stream, widescreen, sequence skip, stage warp, co-op |

## F-TURN

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-TURN.2 | `game/frame/frame_driver.cpp:x4::frame::FrameDriver::stepFrame` — an armed warp, then the field service and the retail draw prefix, `UpdateTasks`, suffix |
| 2 | psxport F-TURN.2 | `game/frame/vsync_sync.cpp:deliverField` — IRQ-0, pad, SPU, snapshot and presentation commit once per field |
| 3 | psxport F-TURN.3 | `game/execution/bios_threads.cpp:Service` — OpenTh/ChangeTh/CloseTh under the untouched retail scheduler |
| 4 | psxport F-TURN.4 | `game/runtime/runtime.cpp:x4::Runtime::reportRun` — VRAM-rect queue and task-turn censuses |

## F-INPUT

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-INPUT.1 | `game/runtime/runtime.cpp:x4::Runtime::deliverPad` — `StockPadBuffers` at `0x80166D68`/`0x8012F46C` |
| 2 | psxport F-INPUT.1 | `game/input/sequence_skip_overrides.cpp:registerOverrides` — Start held in any dialogue raises the guest's Cross edge; Start on the weapon get or the boss presentation enters its closing step; `game/input/sequence_skip.cpp:SequenceSkip::skipBossIntro` — Start during a boss music count ends the count and the gauge fill |
| 3 | psxport F-INPUT.1 | `game/runtime/runtime.cpp:x4::Runtime::padPorts` — two controller ports while `PSXPORT_X4_COOP` is on; the second controller (or `p2` on the control channel's pad verbs) is port 2 |
| 4 | — | `game/coop/coop.cpp:x4::coop::Coop::tick` — a pad-2 Start edge (`0x80166D54`) joins or leaves player 2; player 2's pass, draw, hit retries and the midpoint camera (`docs/plans/0046-drop-in-co-op.md`) |

## F-CD

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-CD.1 | `game/runtime/runtime.cpp:x4::Runtime` — `StockLibcd`; `x4::stockCdSync`/`stockCdControl` are its bodies for the title wrappers |
| 2 | psxport F-CD.1 | `game/media/fast_wait.cpp:load_synchronously` — each measured load completes in one call, no loading screen |
| 3 | psxport F-CD.1 | `game/media/stream_startup.cpp:run` — the STR read, completed through the DMA-3 entry of `StockDmaCallbacks` |

## F-VOID

| hop | joins | owner |
|---|---|---|
| 1 | — | `game/player/void_out.cpp:registerOverrides` — `PSXPORT_X4_VOID_OUT`: the damage check and the four routines that write a killed life; an instant death costs 8 life and puts the player back on a remembered place (`docs/plans/0081-instant-deaths-void-out.md`) |

## F-WIDE

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-WIDE.1 | `game/widescreen/widescreen_controller.cpp:WidescreenPolicy` — the player's aspect, 4:3 while an STR plays |
| 2 | psxport F-WIDE.2 | `game/render/cull_overrides.cpp:registerOverrides` — objects in the margin drawn; gameplay's on-screen byte stays retail |
| 3 | psxport F-WIDE.2 | `game/render/background_overrides.cpp:registerOverrides` — margin tile columns |
| 4 | psxport F-WIDE.2 | `game/render/hud_overrides.cpp:registerOverrides` — HUD packets moved to their screen edge |
| 5 | psxport F-WIDE.2 | `game/render/map_continuation.cpp` — walls carried on beside the camera's bounds; `game/render/menu_backdrop.cpp` — the menus' backdrop |

## F-SAVE

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-SAVE.1 | card `PSXPORT_CARD`, else `card.mcr` under the `megamanx4` user-data directory; `game/runtime/runtime.cpp:x4::Runtime::hostIdentity` — bug reports under `megamanx4` |
| 2 | psxport F-SAVE.2 | `game/save/stage_autosave.cpp:stageClearPrompt` — the stage-clear prompt answered by `0x8001C07C`/`0x8001C4B4`; psxport `CardAutosave::keptBytes` rotates the host copies and shows the icon |
| 3 | psxport F-SAVE.2 | `game/save/stage_autosave.cpp:titleMenuInit`/`continueInit` — the title opens on CONTINUE and loads the newest save through the retail step `0x8001EE08` |
| 4 | psxport F-SAVE.2 | `game/ui/saves_page.cpp:loadFrame`/`saveFrame` — the list of saves over `game/save/saved_games.cpp`; `game/ui/title_menu.cpp` — LOAD GAME |

## F-OPTION

| hop | joins | owner |
|---|---|---|
| 1 | — | `game/ui/options_menu.cpp:OptionsMenu::titleInput`/`pauseOption` — OPTION opens psxport's menu with the title's own document (`assets/menu/`, `x4::Runtime::menuSkin`) over the title menu and the pause menu |
| 2 | — | `game/ui/game_options.cpp:onFieldStart` — the game's speakers (`0x80171EA9`) and button map (`0x800EE430`) follow the settings file before each frame |
| 3 | — | `game/ui/options_menu.cpp:OptionsMenu::enterButtonSetup`/`leaveButtonSetup` — the retail button configuration `0x8002A41C` from the menu's Button setup row, and back onto it |

## F-DEBUG

| hop | joins | owner |
|---|---|---|
| 1 | psxport F-DEBUG.1 | `game/debug/debug_menu.cpp:x4::DebugMenu` — `warp <stage>/<part>` (catalogue of the 13 stage names, parts 0 and 1) |
| 2 | psxport F-DEBUG.1 | `game/debug/stage_warp.cpp:StageWarp::applyArmed` — engine state 4 with the stage and part, applied by the frame driver at a frame boundary |
| 3 | psxport F-DEBUG.2 | `game/debug/stage_warp.cpp:StageWarp` — the picker's 13 stages, legal while a stage is running |
| 4 | psxport F-DEBUG.1 | `game/debug/stage_warp.cpp:StageWarp::armClear` — `stageclear` sets the retail clear cause (`engine+0xF`, `0x801418CC`) at a frame boundary while a stage runs |
| 5 | psxport F-DEBUG.1 | `game/debug/stage_warp.cpp:StageWarp::armDoor` — `bossdoor` stands X against the nearest closed door ahead, which opens through its own touch test; `warp <stage>/<part>/<checkpoint>` arrives at the checkpoint's room entry |
