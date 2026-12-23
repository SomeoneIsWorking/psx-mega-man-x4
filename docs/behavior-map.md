# Behavior-difference map — every INTENTIONAL divergence from the retail game (managed by tools/behavior.py)

Durable ledger of SANCTIONED deviations from the byte-exact reference. Primary axis = GUEST-MEMORY AFFECT (how much canon guest state a deviation touches). One `## ` block per
deviation, grouped by affect. `tools/behavior.py` = view · `... <words>` = search · `... check` = gate (a canon-affecting change must be comparison-suppressed).

**By affect:** 9 full
**By status:** 9 implemented

---

### **affect: full** — DELIBERATELY changes canon guest state. MUST be force-suppressed under the typed comparison-run role (`guard` required) so byte-compares stay clean by construction.

## coop
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** PSXPORT_X4_COOP (read via x4::coopOn(), psx::config::enh_int, in x4::coop::Coop::tick and x4::Runtime::padPorts; the settings menu row "Co-op (Start on pad 2)")
- **original:** single player only: one player struct, one camera target, pad slot 0 routed to it
- **altered:** a second player joins mid-play as the other hunter (Zero when player 1 is X) with its own gauge under player 1's; it plays only while player 1 is in free play, is withdrawn through scripts, doors, deaths and stage loads, and rejoins beside player 1; its own death runs the retail death state and it returns at full life
- **guard:** force-suppressed by psx::config::enh_int() in typed comparison runs; every read site calls coopOn()
- **owner:** game/coop/ (knob and menu row in game/title/enhancements.cpp; gauge composed by game/render/hud_overrides.cpp)
- **notes:** Player 2 is a projected copy of the per-player blocks (`docs/plans/0046-drop-in-co-op.md`, `external/mmx4/docs/re-player-object.md` §6); the engine block is restored after each of its passes. With nobody joined every co-op override runs only the retail body; a pad session leaves guest RAM byte-identical to the same build with the knob off. A comparison is meaningful only with this off.

## fastwait
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** PSXPORT_X4_FASTWAIT (read via psx::config::enh(x4::fastWaitCvar()))
- **original:** direct request issuer 0x80013890 and archive request issuer 0x80013AD8 start asynchronous ReadN transfers; ready callbacks 0x80013A20/0x80013E68 consume one sector at a time, and wait bodies 0x80014C70/0x80014A90 yield between polls while the loading-presentation task 0x80013530 draws
- **altered:** each measured issuer owns the complete load as one native call: its original guest setup runs once through Lightrec, title-owned code reads the request table's LBA/byte count, feeds consecutive raw sectors to the original guest callback with the retail FIFO cursor at raw+12, drains archive postprocess 0x80014780 after each callback, and requires terminal state 2 before returning. The retail wait predicates are therefore already terminal and execute zero yield/draw iterations; 0x80013530 is omitted.
- **guard:** force-suppressed by psx::config::enh() in typed comparison runs; every read site calls it
- **owner:** game/media/fast_wait.{h,cpp} (per-Core synchronous load owner + scoped libcd leaves), game/execution/native_overrides.cpp (image-scoped issuer/leaf registration)
- **notes:** User directive 2026-08-24: remove every loading screen; the loading coroutine becomes one synchronous call. Archive handlers 0x800142BC/0x80014514 reject seven outstanding records; retail main calls consumer 0x80014780 once per loop, so the synchronous owner pumps it after every ready callback and requires processed/enqueued counters to match within the measured 16-slot ring. The native frame-loop migration now traps every guest VSync mode, including the former setup/query exceptions inside this route. The loader's non-VSync mechanics remain focused-test-covered, but it is not currently a working product claim until those calls move to direct native timing owners and a new launch verifies the combined route. This enhancement deliberately changes guest timing/state and makes no byte-exact claim.

## skip
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** PSXPORT_X4_SKIP (read via psx::config::enh(x4::skipCvar()))
- **original:** every dialogue box (the Hunter H.Q. briefing, engine state 3 sub-state 10, and the in-stage dialogues 0x80021D20 runs) types each page and waits for a face-button edge before the next; the weapon get (engine state 7) and the boss presentation before an unbeaten maverick's stage (engine state 3 sub-state 11) run their timers to the end
- **altered:** while Start is held in a dialogue the guest's Cross edge is raised every fourth field, so the retail dialogue owner runs every page to its end (the briefing reaches the stage start in about 100 fields instead of about 1,100 with a Cross tap per page); a Start edge on the weapon get (sub-state 1 steps 0-4) or the boss presentation (sub-state 11 steps 3-5 and 7; step 6 clears the flash filter and is left to finish) writes that screen's closing step (7/1 step 6, 3/11 step 8 with its timer at 1), which fades out through the guest's own fade and hands over as retail does; a Start taken during a fade-in waits for it to end
- **guard:** force-suppressed by psx::config::enh() in typed comparison runs, and the pad route override reads it before touching a guest word
- **owner:** game/input/sequence_skip.cpp
- **notes:** The end state is the one the retail route leaves: engine, misc, item and entity blocks were byte-identical to the Cross-tap route at the first controllable field of stage 1 (the player's animation counter differs by the sub-field alignment). The gate is the dialogue update's own active byte (abc_object +0xC, 0x8013BC34), so every caller of 0x80022730 is covered; the other sequences are listed in `docs/project-state.md` S011.

## autosave
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** PSXPORT_X4_AUTOSAVE (read via psx::config::enh(x4::autosaveCvar()))
- **original:** after a stage clear engine state 9 asks "save?" and a Yes enters the card menu (engine state 12); the title menu opens on GAME START and CONTINUE walks the card and slot screens and the "use the current data" choice
- **altered:** the question is skipped: the retail fill 0x8001C07C and write 0x8001C4B4 run into a fresh file image and the result is kept as a host copy (newest plus three backups; the card is restored, so a manual save is never touched) and the engine moves to sub-state 4, the retail No answer; the title menu opens with CONTINUE selected when a save exists and CONTINUE loads the newest copy (autosave or a retail save made through 0x8001C4B4) straight through the retail step 0x8001EE08; the menu's restore rows make a backup the newest
- **guard:** force-suppressed by psx::config::enh() in typed comparison runs; the prompt and the copy of a retail save read it first and run the retail function when it is off
- **owner:** game/save/stage_autosave.{h,cpp}, psxport `CardAutosave`
- **notes:** a card with all three slots full still never prompts. The copy bytes equal a confirmed retail save made from the same state.

## saves-list
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** none; always on
- **original:** saving and loading walk the card menu: slot 1 or 2, checking, format and create questions, three places, a question, a message; the title menu has GAME START, CONTINUE and OPTION over a PRESS START line
- **altered:** one list of saves, newest first, stands in for both menus; a used place is replaced only after a question that starts on NO; the title menu gains LOAD GAME when a save exists and loses the PRESS START line
- **guard:** no knob, so not force-suppressed in typed comparison runs, which do not enter the card menu; the card's bytes are written by the retail fill 0x8001C07C and write 0x8001C4B4 only
- **owner:** game/ui/saves_page.cpp, game/ui/title_menu.cpp, game/save/saved_games.cpp
- **notes:** docs/plans/0078.

## quick-transitions
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** PSXPORT_X4_FAST_FADES, PSXPORT_X4_FAST_DOORS (read via x4::enhancementOn, psx::config::enh_int)
- **original:** every menu fades at 8 levels a frame (32 frames); a touched door opens, X walks 0xA400 of a pixel a frame while the camera's bound moves 2 columns a frame into the next room, and the door closes
- **altered:** the pause menu's and the front-end menus' fades take a step of 32; a door's opening, walk and closing steps run three times a frame and the camera's bound moves 6 columns
- **guard:** force-suppressed by psx::config::enh_int() in typed comparison runs; every entry reads its knob first
- **owner:** game/frame/quick_transitions.cpp
- **notes:** X ends the walk where retail does: walk and camera are sped up alike, and 0x80028690 clamps the bound to its target.

## auto-charge
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** PSXPORT_X4_AUTO_CHARGE, PSXPORT_X4_QUIET_CHARGE (read via x4::autoCharge and x4::enhancementOn, psx::config::enh_int)
- **original:** X charges while fire is held and shoots the charge on release; the charge sound repeats until then
- **altered:** with fire up the charge owner 0x80037FF0 is shown the button held, so X charges by himself and a press shoots what is charged; the sound can be stopped when the charge is full
- **guard:** force-suppressed by psx::config::enh_int() in typed comparison runs; off by default
- **owner:** game/player/auto_charge.cpp
- **notes:** the held words are put back after the call, so firing, weapon switching and the special button read the real pad.

## void-out
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** PSXPORT_X4_VOID_OUT (read via x4::enhancementOn, psx::config::enh_int)
- **original:** a pit, spikes, being crushed, the moving wall and the chaser's left screen edge kill at any health
- **altered:** each takes 8 of the life gauge and puts the player back on ground they stood on, else on safe ground in view, else at the checkpoint with life and weapons kept; 8 or less left still dies
- **guard:** force-suppressed by psx::config::enh_int() in typed comparison runs; off by default, and off every override runs only the retail body
- **owner:** game/player/void_out.cpp, game/player/terrain.cpp
- **notes:** docs/plans/0081.

## calm-webs
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** PSXPORT_X4_CALM_WEBS (read via x4::enhancementOn, psx::config::enh_int)
- **original:** a web Web Spider laid is drawn as one of three webs for a frame and as its knots alone for the next
- **altered:** the dim and the bright web are drawn in turns of 20 frames; the animation, the damage and the movement stay retail's
- **guard:** force-suppressed by psx::config::enh_int() in typed comparison runs; only the frame byte the sprite builder reads changes, for the length of that call
- **owner:** game/render/web_flicker.cpp
- **notes:** issue 0071.

## widescreen
- **class:** pc_enh
- **affect:** full
- **status:** implemented
- **flag:** PSXPORT_X4_WIDESCREEN (read via psx::config::enh(x4::widescreenCvar()))
- **original:** the guest sets up a 4:3 projection and renders the retail composition
- **altered:** with the player's Aspect Ratio row on 16:9 or 21:9, the record path's canvas shows what the guest draws in the margin: extra background tile columns, objects the retail cull hides (drawn only, the retail on_screen byte stays what gameplay reads) and the HUD packets moved to their screen edge; stage objects are placed and retired against the presented width (a gameplay change: enemies are placed and live up to the margin further out than retail); the projection and draw environment stay retail
- **guard:** force-suppressed by psx::config::enh() in typed comparison runs; every read site calls it
- **owner:** game/widescreen/widescreen_controller.cpp, game/widescreen/activity_window.cpp, game/render/background_tiles.cpp, game/render/cull_overrides.cpp, game/render/hud_anchor.cpp
- **notes:** The retail image has one global OFX/OFY/H setup at 160/120/512. On the record path the framework plan keeps OFX 160 and RECT.w 320 (the canvas adds 54 columns each side at 16:9), so the title's projection owner changes nothing the guest draws with. The aspect comes from the player's Aspect Ratio row (`Mods::aspect`, issue 0024); the flag only switches the enhancement off. The placement scans (0x80028E24 strips, 0x80028F58 whole view) and the lifetime checks (0x8002B160, 0x8002B1E8, 0x800B8490) are widened by the presentation margin (`activity_window.*`), so an object is placed outside the margin instead of popping in inside it (a strip reaches back to the last scan's edge on its side, so a margin that grows faster than the camera moves skips no entry: issue 0063), and retires where the widened view ends; this is the only guest-state difference between 16:9 and 4:3 (issue 0044's RAM proof: which placements are live), kept as gameplay; the draw-only on_screen sites stay retail for gameplay; the parallax layer shift and the HUD anchor move packets only as drawn (`HostPackets::moveX`), never in guest RAM; the background margin reaches at most 5 tile columns per side (80 px), so 21:9 is capped. Guest 2D stays as drawn, centred. STR movies hold 4:3. Pixel verification is open: no 16-bit picture past boot is reachable (`docs/issues/0037`).
