---
id: 87
title: X cannot join as player 2 in a game played as Zero
status: open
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

Wanted: member 9 lent for X another way, as his body (member 2) already is: one frame's data at a time, or only the
part a draw uses. A player who presses Start and is refused gets no word of it either.
