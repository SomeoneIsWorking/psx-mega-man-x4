---
id: 66
title: The view shifts as the pause menu fades in, and a room keeps a black side
status: resolved
created: 2026-12-22
updated: 2026-12-23
---

# 0066 — The view shifts as the pause menu fades in, and a room keeps a black side

Player report `20261221-220147` (2026-12-21, Fedora, build 6047476, 16:9, 8x).

In a Web Spider waterfall room the left fifth of the picture is a black bar while playing. When Start opens the
pause menu the whole picture jumps left within one frame as the fade begins, and the bar shrinks. Wanted: the view
stays where it is through the fade, and the bar's area shows the level's art.

## Resolution

The view was taken off as soon as engine state 6 reached the pause sub-state, a fade before the menu shows. The
controller now drops it only while the pause menu itself is up (`0x801754A0` +4 is 1), and the room's margin is filled
as in 0069. Runs of 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, from the report's own state unless said otherwise. The view is the same in every frame of the fade in and out, and the room of the report is filled
across the width.
