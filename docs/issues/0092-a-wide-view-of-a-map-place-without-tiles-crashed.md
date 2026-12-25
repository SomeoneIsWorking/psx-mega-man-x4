---
id: 92
title: The game crashed when the wide view reached a map place without tiles
status: resolved
symptom: in widescreen, high up at the start of Web Spider's jungle, the game crashes
state_items: [S004]
tags: [widescreen, background, crash]
created: 2026-12-25
updated: 2026-12-25
---

# 0092: The game crashed when the wide view reached a map place without tiles

Seen on 2026-12-25 while filming the trailer (plan 0091), twice at the same picture: Web Spider's jungle (1/0), two players,
camera at (395, 228). A crash in `WideBackground::drawLayer`; the code is older than that day, so earlier versions have it too.

Cause: the layer's map names blocks `0x79` and `0x7A` at block columns 3 and 4 of its first row, but the stage's pool holds blocks
`0x00`-`0x78`. The attribute table follows the pool, so its words were read as cells, and one gave page bucket 255 of 8. The
retail view (320 columns) does not come there; the wide view's right margin does at scroll x 395 with the top row in sight.

Fixed: `MapContinuation::block` takes a block past the pool as an empty one.
