---
id: 89
title: X's special weapons do not work out with two players
status: resolved
symptom: X as player 2 has the X-Buster alone; X as player 1 may spoil Zero's picture when he uses a special weapon
state_items: [S008]
tags: [co-op, sprites]
created: 2026-12-25
updated: 2026-12-25
---

# 0089: X's special weapons with two players

Read in the code, not seen:

- A special weapon decompresses its pictures from X's body (archive member 2) into VRAM `0x140,0x20` and below, up to row 95.
  In Zero's game that body is not resident, so `Coop::spawn` gives X as player 2 no weapons.
- Player 2's own body is drawn from the same rows (`0x140,0x20`, 32 rows). With X as player 1, a weapon's pictures land on
  Zero's until Zero's next animation frame, and Zero's on the weapon's.

Fix: player 2 is lent his own body's header and draws from rows of his own, X as player 2 keeps his weapons, each object's
uploads go to the place of the hunter it belongs to, and the tile copies moved to places no stage uses
(`game/coop/counterpart.*`, `coop.*`, `ui_tiles.*`, `game/render/vram_rect_queue.cpp`).

Seen on 2026-12-25 at 1/0 with two players: all eight weapons fired by X as player 1 (tapped and charged) and as player 2
(tapped), with both hunters drawn right. As player 2, X charges only the buster: Zero's game holds no arm part. The same run
showed that Attack fires the chosen weapon and Triangle the X-Buster; the Controls label, `docs/controls.md` and the README
had it the other way round and are corrected.
