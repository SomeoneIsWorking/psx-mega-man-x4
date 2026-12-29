# Codemap — Mega Man X4

Where X4's code lives and what each owner owns. Feature chains are in `docs/features.md`; the
framework side is `external/psxport/docs/codemap.md`. The boot executable is the whole engine (no
overlays); `external/mmx4` is our fork of the AGPL matching decomp, with the RE notes (`docs/`) and the port's names (`docs/our-names.md`, `config/port.us.txt`); it never enters psxport.
`runtime/` and `frame/frame_driver.h` are included through their directory (`"runtime/session.h"`); the other `game/` directories sit on the include path.

Frame loop: owned. `x4::frame::FrameDriver` runs one iteration of gameMain `0x80012024`'s loop and replaces its VSync(0) with one field; a nested VSync(n) inside a task parks the task for n fields (`fieldsForMode`: 0 is one, 1 none), one driver step and field per park (`vsync_sync.*`); the music stream's VSync(3) `0x80016ED4` yields 3 (`music_stream.*`). No wait is extended when the guest clock ran past n.

## Owners

| owner | path | owns |
|---|---|---|
| `createCatalog` | `game/runtime/catalog.*` | The one-title catalog: `SLUS_005.61` identity, disc key and one `x4::Runtime` |
| `x4::Runtime` | `game/runtime/runtime.*` | The `GameRuntime`: crt0 and boot prefix, stock VSync/DMA-callback/libcd/pad bindings, every native override, session, frame driver, Record path, card identity, `warp`, run report |
| `x4::Session`, `session` | `game/runtime/session.*` | Per-Core title state every owner composes; `stockCdSync`/`stockCdControl` |
| `x4::TitleState` | `game/runtime/title_state.*` | The `x4.tasks` machine-state section (`GameRuntime::nativeState`): the task table `bios_threads::Service::save/load/adoptStaged` owns, the wide view (`WidescreenController::saveView/loadView`) and player 2 (`Coop::save/load`) |
| `x4::frame::FrameDriver`, `bootPrefix` | `game/frame/frame_driver.*` | One retail field: armed warp, field service, draw prefix, `UpdateTasks`, suffix; a blocking movie or mid-frame task skips the prefix |
| `deliverField`, `serveVSync` | `game/frame/vsync_sync.*` | The one per-field service (IRQ-0, pad, SPU, snapshot, commit) and libetc VSync `0x800E4DB0` |
| `guest::dispatch`, `guest::call`, `callWithoutKnownReturn` | `game/execution/guest_execution.*` | Guest calls, a retail `jal` site (`CallSite`) and their measured return boundaries |
| `native_overrides::install` | `game/execution/native_overrides.*` | The loading-owner overrides against the authenticated image |
| `bios_threads::Service` | `game/execution/bios_threads.*` | OpenTh/ChangeTh/CloseTh under the retail scheduler; a task's ChangeTh to main ends its turn as a typed `CooperativeYield`, so each turn gets one field of budget; retail `UpdateTasks` on its own fiber so an over-budget task parks it mid-loop (`runUpdateTasks`, `frameInProgress`); each task fiber keeps its own native nesting, so guest interrupts reach task code (`resumeFiber`, psxport issue 0202); a task parked between turns is its registers plus `resumePc`, saved in the machine state and resumed on a fresh fiber |
| `x4::keyLayout`, `x4::touchLayout`, `x4::touchButtonsShown` | `game/runtime/controls.*` | The actions on keyboard, controller and touch screen, and which touch buttons do something now; the reasons are in `docs/controls.md` |
| `pad` constants | `game/input/pad_layout.h` | The two InitPAD receive buffers |
| `input_path::observeField` | `game/input/input_path.*` | Read-only per-field trace of a pad edge (`x4-input-path` channel) |
| `SequenceSkip` | `game/input/sequence_skip*.*` | Start held in any dialogue (abc_object `0x8013BC34`, updated by `0x80022730`) pages it through the pad route `0x80012328`; a Start edge on a screen of `kScreens` (weapon get, boss presentation) enters that screen's closing step; a Start edge during a boss music count (engine +0x36, set by `0x800921E8`) ends the count and the gauge fill; the `x4-skip` debug channel logs engine state/sub-state/step changes with the guest field |
| `cd_controller` | `game/media/cd_controller.*` | Controller reset, libcd command-state clear, published mode |
| `cd_control_boundary` | `game/media/cd_control_boundary.*` | `CdControlB(Pause)` through the synchronous CD owner |
| `startup_cd` | `game/media/startup_cd.*` | The setup transaction at `0x80013588` |
| `stream_startup` | `game/media/stream_startup.*` | STR/MDEC start-up: native read, DMA-3 callback, task parked on the next field |
| `stream_interrupt` | `game/media/stream_interrupt.*` | The `StCdInterrupt` sector-completion boundary |
| `movie_cleanup::State` | `game/media/movie_cleanup.*` | The cleanup at `0x80018E50` with its 1+3+3 fields; `ownsPicture` |
| `music_stream::State` | `game/media/music_stream.*` | XA/BGM Setmode with VSync(3) as three host fields |
| `music_cd` | `game/media/music_cd.*` | XA/BGM 6 -> 5 -> 1 `CdSync`/`CdControl` edges |
| `fast_wait::State` | `game/media/fast_wait.*` | Direct/archive loads as one synchronous call, no loading screen |
| `display_init` | `game/render/display_init.*` | The two retail draw environments without the nested VSync |
| `gpu_timeout` | `game/render/gpu_timeout.*` | `set_alarm` `0x800ECB38` from the native field counter |
| `activity` | `game/widescreen/activity_window.*` | Placement strips, whole-view scan and lifetime checks widened by the presented margins (gameplay change); `ScannedMargins`, the margins of the last scan, so a strip reaches back to the last scan's edge |
| `view_bounds`, `SeenWorld` | `game/widescreen/view_bounds.*`, `seen_world.*`, `view_overrides.*` | The host view camera, stepped after `FUN_800281E8`: it reaches layer 0's clamp window plus, past each bound, the layer-0 tiles a frame already drew (`SeenWorld`, per stage part); it eases toward the split nearest the window's centre at `+0x47` per frame beyond the camera's motion, cutting only when the camera moves more than its follow step `+0x48`; non-looping layers' maps limit the picture, which `psx::present::fitWindows` pillarboxes in place; a bar that opens or closes fades one 5-bit level per frame (`SideVeil`), drawn as a subtractive rectangle after the table's last packet before `DrawOTag` (`WidescreenController::veilBars`); the HUD hugs the unveiled edge and placement scans keep to the bounds (`roomMargins`); outside a stage the view is the whole widening except the boss presentation, a 4:3 card pillarboxed to its window (`screenView`) |
| `filledColumns`, `isScreenPicture`, `inHallArena` | `game/widescreen/layer_reach.*` | How far a layer's art is drawn beside the 4:3 window |
| `camera_layers` | `game/widescreen/camera_layers.*` | Layer 1/2 scroll rules from the mode tables `0x800F3140`/`0x800F3164` (`layerShift`), loop blocks `+0x4D..+0x4E` and `FUN_80027344`'s wrap |
| `VisibilityCull`, `WidenedObjects` | `game/render/visibility_cull.*`, `widened_objects.*`, `cull_overrides.*` | Retail cull box and the margin objects lent `on_screen` for the draw pass only; the widened box (`presentedCull`) takes the drawn columns and each layer's shift |
| `arena` | `game/render/arena_packets.*` | The draw pass's scratchpad packet arenas: cursors, the packets written since a point, a packet's leftmost x and words, `moveX` and `replace`, which have the walk draw a packet moved or as other words (`HostPackets`) while guest RAM keeps retail's |
| `layer_objects` | `game/render/layer_objects.*` | The four layer-relative object draws (`0x80024334`, `0x8002588C`, `0x80024920`, `0x80024B9C`): their packets move by the shift of the layer the object's background byte names; a sprite frame of no pieces draws nothing |
| `web_flicker` | `game/render/web_flicker.*` | The frame Web Spider's laid webs are drawn with, steady instead of flashing |
| `menu_backdrop` | `game/render/menu_backdrop.*` | The menu screens' patterned backdrop (`0x80016124`) continued over the margins |
| `MapContinuation` | `game/render/map_continuation.*` | A layer's map as the margins draw it: walls carried down through empty blocks beside the camera's bounds |
| `LayerMap` | `game/render/layer_map.*` | A camera layer's block map and cells, bounds-checked |
| `quick_transitions` | `game/frame/quick_transitions.*` | Menu fades and door passages at a faster pace |
| `lives` | `game/player/lives.*` | Infinite Lives: the respawn that takes a life always finds one |
| `VoidOut` | `game/player/void_out.*` | Pits, spikes and crushers cost life and put the player back: the causes, the places they stood, the camera's way back, the chaser held in view |
| `Terrain`, `TerrainBox` | `game/player/terrain.*` | The stage map as a body meets it: floor, rock, spikes, and whether a body can stand somewhere |
| `auto_charge` | `game/player/auto_charge.*` | X charging by himself, the full charge's sound silenced |
| `WideBackground`, `MarginBatch`, `spliceMargins` | `game/render/background_tiles.*`, `background_overrides.*` | Each layer's retail sprites drawn moved by its view shift (`HostPackets::moveX`, guest RAM untouched); the margin tile columns built from the block map after the layer draw (`0x80026AA0`) and inserted as `HostPackets` after its splice (`0x80026894`), where retail would have linked them |
| `draw_info` | `game/frame/draw_info.h` | The two retail DRAWINFO buffers: ordering-table slots and the DrawOTag root |
| `HudAnchor` | `game/render/hud_anchor.*`, `hud_overrides.*` | The HUD pass: the retail HUD, player 2's gauge, then every packet moved to its screen edge |
| `vram_rect` | `game/render/vram_rect_queue.*` | The eight-entry VRAM rectangle upload queue; `decompress` for an owner that uploads a player graphic itself |
| `sprite_data_fixes` | `game/render/sprite_data_fixes.*` | Wrong tiles in the disc's own sprite frames, put right when the object starts |
| `pause_life` | `game/ui/pause_life.*` | The pause menu's life bar without the pending-hit bit |
| `title_quad` | `game/ui/title_quad.*` | The white quad behind the MEGAMAN logo |
| `text_fonts` | `game/ui/text_fonts.*` | The three text fonts of the page at (960, 256) as psxport outline fonts, and which packets draw them |
| `menu_text::Text` | `game/ui/menu_text.*` | Lines of text and buttons the port writes on a menu screen in the game's own fonts |
| `save::SavedGame` | `game/save/saved_games.*` | The card's places, the autosave copies and the game in memory as one list, and the retail write of one place |
| `SavesPage` | `game/ui/saves_page.*` | The list of saves in place of the card menu, loading (title object state 9) and saving (engine state 12) |
| `TitleMenu` | `game/ui/title_menu.*` | The title menu's LOAD GAME row |
| `options_menu::OptionsMenu` | `game/ui/options_menu.*` | OPTION, in the title menu and in the pause menu, opens the port's menu over that screen (plan 0086) |
| `game_options` | `game/ui/game_options.*` | The game's speakers follow the settings file; its button map is kept at retail's, since the port's Controls page changes the buttons |
| the menu's document | `assets/menu/` | `menu.rml`, `menu.rcss`, the font (`tools/art/menu_font.py`) and arrows (`tools/art/menu_arrows.py`), built in by `psxport_add_menu_skin` |
| `WidescreenPolicy`, `WidescreenController` | `game/widescreen/widescreen_controller.*` | Requested aspect, the per-Core projection plan and cull margin, and the wide view, which the machine state carries; the view returns to the camera outside a stage, and the pause menu itself shows without it |
| `save::registerOverrides` | `game/save/stage_autosave.*` | The stage-clear save prompt (engine state 9 sub-state 0 `0x80020B1C`) answered by the retail fill/write and kept as host copies by psxport `CardAutosave` (host-only); retail saves copied through `0x8001C4B4`; the title menu init `0x8001D7D0` setting the cursor to CONTINUE and the decision `0x8001EC90` loading the newest save; `stageclear` is in `game/debug/stage_warp.*` |
| `StageWarp` | `game/debug/stage_warp.*` | The stage arrival through engine state 4 (checkpoint byte rewritten when state 5 is next, since state 4 clears it), `stand` (X placed at a world point once landed, as the room entry sets him; the camera follows), `bossdoor` (X stood against the nearest closed door ahead by the door and player hitboxes, so the door's own touch test `0x800C1E7C` opens it) and the `stageclear` cause, applied at a frame boundary |
| `coop::Coop`, `coop::PlayerTwo` | `game/coop/coop.*`, `game/coop/player_two.*` | Drop-in player 2: pad-2 Start join/leave, the projected per-player blocks, player 2's tick pass, draw, VRAM upload, retried hits and the midpoint camera |
| `coop::UiTiles` | `game/coop/ui_tiles.*` | Copies of the counterpart's UI texture tiles in VRAM no stage uses (pages 5 and 31), for player 2's gauge and effect sprites, and its pieces' packets drawn with them and its palette rows |
| `coop::placeHud` | `game/coop/player_two_hud.*` | Player 2's gauge: the retail HUD pieces' packets drawn under player 1's (`HostPackets::replace`, guest RAM untouched), their tiles copied from the counterpart's UI texture |
| `coop::Counterpart` | `game/coop/counterpart.*` | The other hunter's archive and stage palette read from the disc, its members lent into the resident slots while player 2 is projected |
| `coop::CounterpartSounds` | `game/coop/counterpart_sounds.*` | The other hunter's two sample banks in the host's second sound RAM, and its bank tables lent to the game's sound calls made for player 2 |
| `PlayerLens`, `CameraLayerLens`, `PadLens` | `game/title/player_object.h` | Read-only views of the player, camera layer and pad structures |
| `widescreenCvar`, `coopCvar`, `fastWaitCvar`, `skipCvar` | `game/title/enhancements.*` | The `pc_enh` knobs (`docs/config.md`) |
| launcher | `tools/run.py`, `tools/resolve_disc.py`, `tools/extract_exe.py` | Disc resolution, extraction and authentication for the zero-argument launch |
| live driver | `tools/live_play.py`, `tools/title_prompts.py` | Headless control-channel input, front-end census, captures |
| checks | `tools/behavior.py`, `check_license_containment.py`, `run_end.py` | Behaviour-map, AGPL containment scan, run-end report parsing |
| disc files | `tools/discdump.py` | Lists or extracts disc files through psxport's `discdump` |

## Where new work goes

- A guest function X4 replaces → the directory owning its subsystem, installed from `x4::Runtime::registerOverrides`.
- Per-Core title state → `x4::Session`.
- A per-field host service → `deliverField`.
- A cadence decision → `x4::Runtime::interpolates`.
- A widened draw → `game/render/`; the value gameplay reads stays retail.
- A title knob → `game/title/enhancements.*`, `docs/config.md`, `docs/behavior-map.md`.
- A debug route to a screen → `game/debug/`, declared in `x4::DebugMenu` (`game/debug/debug_menu.*`), applied by `x4::frame::FrameDriver`.
- Co-op → `game/coop/`, its overrides installed from `x4::Runtime::registerOverrides`, its state in `x4::Session`.
- Anything every title shares → psxport. AGPL-derived code stays here (`LICENSING.md`).
