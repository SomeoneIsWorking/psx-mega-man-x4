---
id: 87
title: X cannot join as player 2 in a game played as Zero
status: resolved
symptom: with co-op on and Zero as player 1, Start on the second controller does nothing
state_items: [S004]
tags: [co-op]
created: 2026-12-25
updated: 2026-12-25
---

# 0087: X cannot join as player 2 in a game played as Zero

Seen on 2026-12-25 while filming the trailer (plan 0089), in the train (8/1), Web Spider's jungle (1/0) and the lava cave
(4/0): Zero stands in free play, Start on pad 2 is pressed, nobody comes. The log says

    player 2 cannot join: ARC/PL00_U.ARC member 9 is 36696 bytes, larger than the resident 28616

`Counterpart::load` lends five members of the other hunter's archive into the resident one's places and refuses a member
that does not fit. X's member 9 is 8,080 bytes larger than Zero's, so in Zero's game the join is always refused. Plan 0046
says each lent member is no larger than the resident one; that holds only for Zero beside X, the way co-op was tried.

Fixed 2026-12-25, no guest memory added:

- A lent member larger than the resident one (X's 9 and 15, 58,892 bytes) stands at the end of the resident body (member 2,
  205,768 bytes) with its scratch word on it, only while player 2 is projected. No player 2 pass reads the resident body.
- X's buster shots come from a flash effect in the shared effect pool (`visual_02_charge_muzzle_flash`), which ran later in the
  world's pass, for player 1. Player 2 now has effect pools of its own (visuals `0x8013E510`, misc `0x80173CA0`), run and
  drawn in its passes.
- Effect sprites read the UI texture (member 1), of which only player 1's is in VRAM. `coop::UiTiles` copies the tiles that
  differ into the free rows of page 5, as player 2's gauge already did.

Seen in the jungle: X joins Zero, walks, jumps, dashes, slides on a wall, fires, charges and lets go; shots, glow and gauge
have their own pictures and colours. X brings the X-Buster alone (0088).
