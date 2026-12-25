---
id: 89
title: X's special weapons do not work out with two players
status: open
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

Way out: player 2's body and the weapon pictures on rows of their own in page 5 (rows 64-175 hold player 2's tile copies, 98 at
most), and for player 2 the body's header lent and `vram_rect::append` given the frame from the counterpart's body.
