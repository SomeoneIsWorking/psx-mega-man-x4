---
id: 55
title: Box destruction lingers outside 4:3
status: open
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

Still open: not yet shown in play. The reported box sits beyond a ledge that a short walk from `warp 0/1/0` does
not pass (X stops at 693, camera 533). Putting box 0 (x 576) through the same transition by writes at screen x 349
proved nothing, since retail's own cull already admits it there.
