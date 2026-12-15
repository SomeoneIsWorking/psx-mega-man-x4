---
id: 53
title: Wide margins show unfinished or black level areas
status: open
created: 2026-11-12
updated: 2026-12-15
---

# 0053 — Wide margins show unfinished or black level areas

User, 2026-11-12, Fedora (feedback report `20261112-154058`, Mega Man X4): move him left so this does not show

User, 2026-11-12, Fedora (feedback report `20261112-154132`, Mega Man X4): the margins are wrong

User, 2026-11-12, Fedora (feedback report `20261112-154209`, Mega Man X4): the margins are wrong again

User, 2026-11-12, Fedora (feedback report `20261112-153948`, Mega Man X4): keep the camera from showing this part

User, 2026-11-12, Fedora (feedback report `20261112-154304`, Mega Man X4): again, keep the camera from showing this part, or draw the area behind it

User, 2026-12-03, Fedora (feedback report `20261203-195159`, Mega Man X4): the left box is spare space the camera can avoid; the right box is a glitch

User, 2026-12-03, Fedora (feedback report `20261203-195924`, Mega Man X4): extend the background over this area or hide it

User, 2026-12-03, Fedora (feedback report `20261203-200052`, Mega Man X4): fixed on landing, but this area stays black

User, 2026-12-03, Fedora (feedback report `20261203-200113`, Mega Man X4): asks again why this happens

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261112-154058` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Note, 2026-12-05: reports `20261112-153948`, `-154132` and `-154209` were fixed under issue 0044 (view
bounds `2f699c7`/`edc8d3a`/`5d3c9ac`, margin arena `370356e`), shown there on their pads. Still open: `-154058`,
`-154304` and the 2026-12-03 reports.

Transcripts, 2026-12-05: for the reports still open, no user word since they were filed and no fix attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

2026-12-15, from 0054: at the left bound of Intro part 1 (`warp 0/1/0`, camera 0, view offset 54), about 27 native
columns at the left of the 16:9 picture stay black before and after landing. The user called it space the camera
can avoid.

Fixed 2026-12-15 for the 2026-12-03 left-bound reports (`20261203-195159`, `-200052`, `-200113`): a parallax layer
that does not loop (layer 2, mode 4, at half the camera) was shifted to stand as at camera + view offset, which near
a left bound put its map column 0 inside the picture, and the picture pillarboxed what was left of it. A layer that
scrolls with the camera is now held inside its map across the view's widening (`camera_layers::layerShift`), so near
a bound it scrolls with the camera instead of ending inside the view. Shown on `warp 0/1/0` and `warp 1/0/0` walking
right from camera 0 to 160 (presents every 6 frames: no black columns, the background moves without a step;
`scratch/x4-reports/runs/ew1`, `ew2`).

Still open: `20261112-154058` and `-154304` are boss rooms whose camera bounds are one column (2976..2976,
4848..4848), narrower than the wide view, so the sides beyond the room are pillarboxed; the user asks for the room
behind drawn or the camera to avoid it. `20261203-195924` is the boss intro card (engine state 3), a 4:3 screen whose
sides show the stage's scrolling band beside a black block.

2026-12-15: the one-column boss rooms `-154058` (2976..2976) now draw the seen approach in the margin instead of bars
(0051/0052 change, `runs/mb3`); `-154304` (4848..4848) not checked.
