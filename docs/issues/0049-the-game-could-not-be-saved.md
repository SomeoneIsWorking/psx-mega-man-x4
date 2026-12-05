---
id: 49
title: The game could not be saved successfully
status: resolved
created: 2026-12-02
updated: 2026-12-05
---

# 0049 — "The game could not be saved successfully"

User, 2026-12-02 (device not named; a photo of the screen): a photo from Mega Man X4, showing the retail warning screen
"WARNING / THE GAME COULD NOT BE SAVED SUCCESSFULLY. / PRESS ANY BUTTON" over the blue X4 backdrop.

Observed: a save ends in the game's failure screen. Expected: the save is written to the memory card and the game
goes on as after a retail save.

Cause: the save routine `0x8001C8F4` opens `bu00:BASLUS-00561` without FASYNC (mode 2) and calls `write(fd, buf,
0x2000)` until it returns 0x2000, 30 tries with a VSync(2) between them, then reports failure. psxport's
`memcard.cpp` `file_write` answered 0 for every card fd, the async answer libmcrd waits on, so each retry wrote
the save again further along the card until the writes ran past frame 1023, and the game showed the warning.

Fix (psxport): an fd opened without FASYNC (0x8000) answers read/write with the byte count, or -1; an async one
still answers 0 and finishes through the card event.

Shown 2026-12-02 on the built product through the debug channel: `call 0x8001C8F4 0x801E0000 0 0x2000` returns 0
after one write and the routine's own 0x200-byte read-back; the load routine `call 0x8001CB24 0x801E4000 0`
returns 0 and the bytes match. Before the fix the same call got 0 from the write and went into the retry wait at
0x8001CA94. The save screen itself was not reached: it needs a cleared stage and the title has no warp to it.
Layout follow-up: psxport issue 0215.

Resolved by psxport `3811660e` (fix(card): sync card files answer read/write with the byte count).
