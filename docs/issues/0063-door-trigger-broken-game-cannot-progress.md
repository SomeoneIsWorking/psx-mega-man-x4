# 0063 — Door trigger broken, game cannot progress

User, 2026-12-03, Fedora (feedback report `20261203-200708-ouch-i-can-t-progress-the-game-further-because-t`, Mega Man X4): "ouch, I can't progress the game further because the door trigger broke X_X"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-200708-ouch-i-can-t-progress-the-game-further-because-t` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

The report state (Web Spider part 0): camera locked at x 0x17A0 (bounds min = max), X at x 6360 past the gate column
and against the wall, the gate never drawn. The stage table `0x800F5020` entry 48 (id 6, pool type 4, x 6304, y 392)
is unplaced (flags 0), and no type-4 object with id 6 is alive. Placing that entry by hand (`call 80028fec` over its
box) brings back the gate behind the waterfall.

On HEAD (`warp 1/0/4`, camera, bounds and X written into the corridor below the gate, then right held) a trace of
the strip scan showed it: at camera 5871 -> 5873 the presented margins went from 54/54 to 0/108, so the right strip
jumped from columns 6261..6293 to 6317..6349 and the gate's column 6304 fell in the 24-column gap between them.

## Cause

`game/widescreen/activity_window.cpp:stripBoxes` placed only retail's 0x20-column strip at the widened edge, so when
a side's presented margin grows by more than the camera moved in one tick (here the room's left bound reaching the
camera recentres the view and the right margin doubles) the entries between the last edge and the new strip are
never placed. The gate is entry 48, the type-4 object `0x800C1390` whose destruction (`0x800C14F0`, hp 0x20) sets
`0x801721E6` and opens the way; with it unplaced X walks through its column and the camera lock never releases.

## Fix

`stripBoxes` takes the margins of the last scan (`activity::ScannedMargins`, in `x4::Session` and the `x4.tasks`
machine-state section, version 3) and widens each side's strip inward by the columns that side's margin grew by,
scanning that side also when only its margin grew. At margin 0 the boxes are retail's.

Proof 2026-12-05 (`scratch/i0063/fix3`, 16:9, `ires=0`, sink 3840x2160): the same corridor walk with Square tapped
places entry 48 (flags 1), the gate is drawn behind the waterfall, the buster breaks it (`0x801721E6` = 1, entry
flags 0x80), and the stage moves on to the next jungle area with X controllable (`fix3/sheet.png`). The report's own
state cannot be loaded on HEAD (issue 0064) and, written at title-state version 2, not by this build either.

Status: fixed.
