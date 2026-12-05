---
id: 59
title: Menu drawn on the right
status: resolved
created: 2026-12-03
updated: 2026-12-05
---

# 0059 — Menu drawn on the right

User, 2026-12-03, Fedora (feedback report `20261203-195008-why-is-the-menu-on-the-right-here`, Mega Man X4): "why is the menu on the right here?"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195008-why-is-the-menu-on-the-right-here` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Reproduced 2026-12-05: `warp 1/0/0` (the stage start, camera at its left bound), then Start: the pause menu is drawn
54 columns right of centre with a 108-column black bar on the left.

## Cause

`game/widescreen/widescreen_controller.cpp:WidescreenController::submitFrame` kept the stage's wide view through engine
state 6 sub-state 2, the pause menu `0x80020368`. At a left bound the view puts the 4:3 window 54 columns right of the
camera and pillarboxes the left, and the menu, a 320-wide screen drawn in screen space, was presented in that window.

## Fix

`submitFrame` returns the view to the camera during the pause menu as it does outside a stage, so the menu is
presented centred 4:3; on resume the view steps from the camera to its bound target the next tick.
`StageWarp::kPauseMenu` is the one sub-state constant (it moved from `sequence_skip.h`).

Proof (`scratch/i0059/fix/sheet.png`, 16:9, `ires=0`, sink 3840x2160): stage start wide, the pause menu centred with
equal bars, and after Start again the same wide framing as before the pause.

Fixed in `0725426`.
