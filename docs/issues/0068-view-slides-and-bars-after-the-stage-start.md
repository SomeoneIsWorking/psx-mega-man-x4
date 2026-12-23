---
id: 68
title: The view slides after a stage start and opens a bar over art it showed
status: resolved
created: 2026-12-22
updated: 2026-12-23
---

# 0068 — The view slides after a stage start and opens a bar over art it showed

Player report `20261221-220741` (2026-12-21, Fedora, build 6047476, 16:9, 8x).

At Web Spider's start the wide view first shows the level to the left edge of the picture. As X starts to run it
slides and a bar closes over art that was on screen a moment before. The slide has no use: the art is there.

## Resolution

The same cause as 0070. Web Spider's stage object moves the jungle layer itself (mode 5), and the view gave such a layer no
shift: at the start it stood 54 columns off, slid as X ran, and its left edge limited the picture, so a bar closed
over art that was there. The layer's shift is now computed from the stage object's own law (`ownedTerm`,
`game/widescreen/camera_layers.cpp`).

Shown 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, against a build of `e26d714` over the same psxport. `warp 1/1/0`, then right: before, the picture's left limit is 0 while the view takes 1 to 7 columns and the bar
fades in and out; now the limit equals the view in every frame and no bar or slide shows.
