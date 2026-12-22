---
id: 78
title: Players see saves, not memory cards
status: planned
created: 2026-12-22
updated: 2026-12-22
---

# 0078 — Players see saves, not memory cards

Asked for 2026-12-22 for every port; the rules are psxport's `docs/plans/0245-fewer-memory-card-screens.md`. It extends
goal G006 (autosave and Continue). Starts after the player reports 0066 to 0077 have landed.

The card file `BASLUS-00561`, its three slots and its format do not change, and saving by hand stays.

## Known card screens

Not the whole list yet: the card menu's states and messages are still to be read, each with how the player reaches it.

| screen | reached from | state |
|---|---|---|
| "Save?" after a stage clear (engine state 9, `0x80020B1C`) | a stage clear | gone: the autosave answers it (`game/save/stage_autosave.*`) |
| the choice between the current data and the card (title object state 7, `0x8001EC90`) | CONTINUE in the title menu | skipped when a save exists |
| the card menu (engine state 12; slot save `0x8001A710`, write `0x8001C4B4`, card status `0x8001CDE4`) | saving by hand, or loading from the card | to list, message by message |

## Next

1. List the card menu's states and texts, and what leads to each.
2. Decide each by 0245's rules and change them one screen at a time, through that screen's own guest transition.
