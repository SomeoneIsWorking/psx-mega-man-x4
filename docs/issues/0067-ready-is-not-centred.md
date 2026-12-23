---
id: 67
title: The READY lettering is drawn off centre and twice
status: resolved
created: 2026-12-22
updated: 2026-12-23
---

# 0067 — The READY lettering is drawn off centre and twice

Player report `20261221-220723` (2026-12-21, Fedora, build 6047476, 16:9, 8x).

At a stage start the READY word stands left of the middle, its first letter cut by the left edge, with the word
drawn a second time right after it. Retail's word is centred in its 4:3 picture.

## Resolution

The wide view stands off the camera at a level's edge (54 columns at a start), but what is placed on the screen itself
did not move with it, so READY kept the camera's middle. `LayerShifts::screen` now moves screen-placed sprites, and their
cull, by the view's offset. The word shown twice is retail's own ending: two copies fly apart; off centre, the left one
was cut early.

Shown 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, against a build of `e26d714` over the same psxport. `warp 3/0/0` and `warp 1/1/0`: before, the word stands left of the middle; now it is in the middle from its first
to its last frame, where the 4:3 run has it.

Seen and not looked into: in 3/0/0's room, which is bounded at 4:3, an object waiting past the right edge is drawn on the
black side, before and after this change.
