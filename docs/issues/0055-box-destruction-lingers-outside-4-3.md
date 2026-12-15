---
id: 55
title: Box destruction lingers outside 4:3
status: resolved
created: 2026-12-03
updated: 2026-12-15
---

# 0055 — Box destruction lingers outside 4:3

User, 2026-12-03, Fedora (feedback report `20261203-195323`, Mega Man X4): a box destroyed outside the 4:3 area lingers for a moment

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195323` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

## Cause and fix (2026-12-15)

The report's RAM (read by bytes, 0064) has item 26, a box (item id 1), in state 2 at x 1072, outside the 4:3 view,
with its debris objects at 1047-1094. A box's state 1 (`FUN_800BED6C`), once `FUN_8002DD04` reports it destroyed,
writes on_screen 0, a 60-frame timer and state 2; state 2 spawns the explosion and never calls a cull site again.
`WidenedObjects` kept the entry a cull site recorded while the box sat in the margin and raised its on_screen for
every draw pass, so the destroyed box kept drawing until its object was freed.

Fix: each pool updater (main, weapon, shot, visual, effect, item, misc, unk, quad, layer; their ranges, strides,
freeze bytes and stage-halt gate from the updaters' loops) is overridden to forget the widened entries of the objects
it is about to run before calling the original (`WidenedObjects::beginUpdate`), so an object is drawn widened only
while its own update still culls. Objects a frozen or halted pool skips keep their entries.

Shown 2026-12-15 (`scratch/x4-reports2/runs/x2`, `x3`, 16:9, `ires=0`, sink 3840x2160, unpaced): `warp 0/1/0`,
then the new `stand 821 443` debug verb (X placed at the report's spot; the camera follows to 661 as in the report).
The report's box, item 26 at x 1072 (screen x 411, past retail's cull, on_screen 0, drawn only as a widened entry),
is put through its own destroyed transition by writes (on_screen 0, timer 60, state 2, what `FUN_800BED6C` writes).
In both runs it is drawn in the two presents after the writes and gone from the third on, the present
in which its explosion appears; it no longer stays for the 60-frame timer (`x2/sheet2.png`, crops of presents 0-3 of
both runs).

Fixed in `20b395f`; shown with the `stand` verb (`stand 821 443`).
