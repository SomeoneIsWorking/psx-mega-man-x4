---
id: 70
title: The background moves while the view stands still
status: resolved
created: 2026-12-22
updated: 2026-12-23
---

# 0070 — The background moves while the view stands still

Player report `20261221-221136` (2026-12-21, Fedora, build 6047476, 16:9, 8x).

In Web Spider's jungle X runs right, the level itself stays fixed on the screen, and the machinery and trees behind
it slide left. A parallax layer should move only when the view does.

## Resolution

Web Spider's stage object moves layer 1 itself (mode 5: three halves of the camera in the jungle, three quarters before the
boss). The wide view gave a layer in that mode no shift, so while the view stood at a bound and retail's camera still moved, the
layer moved alone. Its shift now follows the stage object's own law.

Shown 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, against a build of `e26d714` over the same psxport. X walking in the report's room, twelve pictures 8 frames apart: before, the background changes over the first five;
now it is pixel-identical in all. Running right after `warp 1/1/0` it starts to move in the same picture as the ground.
