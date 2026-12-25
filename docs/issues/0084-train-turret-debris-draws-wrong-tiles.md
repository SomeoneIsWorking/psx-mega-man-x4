---
id: 84
title: A piece of the train turret's debris draws wrong tiles
status: resolved
symptom: when the turret on the first train car of 8/0 blows up, one flying piece shows a small row of letters and a grey block above it for a moment
state_items: [S004]
tags: [sprites, graphics]
created: 2026-12-23
updated: 2026-12-25
---

# 0084 — A piece of the train turret's debris draws wrong tiles

Seen once on 2026-12-23, as X, after warping to 8/0 and standing at 1500,300: two 16-pixel tiles of one debris piece show
what looks like HUD letters and a grey block. The other pieces look right.

Cause: the disc's own slip. Piece 1 of frame 0x2C of the turret's sprite names tile 0xA8 of a picture that has 0x70 tiles (7/0,
8/0 and 8/1 have the same frame), so it draws whatever is loaded behind it.
Fix: the object's start (`0x80060AC4`, `game/render/sprite_data_fixes.*`) sets the tile the neighbouring frames use, 0x38.
Seen: the hatch flies whole, without letters or grey block.
