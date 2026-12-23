---
id: 69
title: Level art ends inside the wide view and leaves the layer behind it bare
status: resolved
created: 2026-12-22
updated: 2026-12-23
---

# 0069 — Level art ends inside the wide view and leaves the layer behind it bare

Player reports `20261221-220943`, `20261221-221814` (2026-12-21, Fedora, build 6047476, 16:9, 8x).

In Web Spider's shaft the wall left of the ladder stops partway down at the left edge, so a block of the jungle
layer shows through a hole in it: under the wall's outer columns, 0-15% across and 42-79% down in the first report,
0-31% across and 74-100% down in the second. Retail never shows those columns. Wanted: the wall pattern carried on
over the hole.

## Resolution

`MapContinuation` (`game/render/map_continuation.*`): beside the camera's bounds, where retail never looks, an empty
block below a wall is drawn as the wall above it. Collision and the guest's map stay as they are. Runs of 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, from the report's own state unless said otherwise. Both reports'
holes are filled with the wall's own pattern.
