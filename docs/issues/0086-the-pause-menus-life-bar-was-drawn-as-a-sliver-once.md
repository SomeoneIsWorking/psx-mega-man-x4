---
id: 86
title: The pause menu's life bar was drawn as a sliver once
status: resolved
created: 2026-12-24
---

# 0086 — The pause menu's life bar was drawn as a sliver once

2026-12-24, a hidden run on the Ally, 16:9, sink 1920x1080, `fps60` at its default: in the intro stage X quick saved, walked, attacked, quick
loaded, and 2.4 seconds later the pause menu opened. In the one picture taken, 1.5 seconds after the button, the life bar's place was empty and
a thin green line ran from the left edge at half height to the top, as if some corners of the bar's quad were far off.

Not seen again the same day in 62 pictures of eight pauses, four of them after a quick load.

Cause: player life `+0x5C` has bit 7 set on the frame a hit is pending. The gauge's own drawer masks it, the pause menu's
(`0x800179BC`) does not, so pausing on that frame made the bar 128 units too long.
Fix: `game/ui/pause_life.*` gives the menu the life without the bit.
Seen: paused with a hit pending, the bar is drawn as always.
