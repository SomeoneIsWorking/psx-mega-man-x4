---
id: 72
title: The MISSION FAILED screen is a 4:3 card with black sides
status: resolved
created: 2026-12-22
updated: 2026-12-23
---

# 0072 — The MISSION FAILED screen is a 4:3 card with black sides

Player report `20261221-221647` (2026-12-21, Fedora, build 6047476, 16:9, 8x).

The screen's backdrop is a repeating pattern of the game's logo, which could run on to both edges of a wide picture;
it stops at the 4:3 card.

## Resolution

The backdrop every menu screen shares (`0x80016124`) is continued with its own tiles over both margins
(`game/render/menu_backdrop.*`). Runs of 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, from the report's own state unless said otherwise. MISSION FAILED, the options, the button configuration and the lists of saves
reach both edges without a seam.
