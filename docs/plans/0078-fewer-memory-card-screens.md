---
id: 78
title: Players see saves, not memory cards
status: done
created: 2026-12-22
updated: 2026-12-23
---

# 0078 — Players see saves, not memory cards

Asked for 2026-12-22 for every port; the rules are psxport's `docs/plans/0245-fewer-memory-card-screens.md`. It extends
goal G006 (autosave and Continue). Starts after the player reports 0066 to 0077 have landed.

The card file `BASLUS-00561`, its three slots and its format do not change, and saving by hand stays.

## The card screens, and what became of each

| screen | reached from | now |
|---|---|---|
| "Save?" after a stage clear (engine state 9, `0x80020B1C`) | a stage clear | the autosave answers it (`game/save/stage_autosave.*`) |
| the choice between the current data and the card (title object state 7, `0x8001EC90`) | CONTINUE | gone: CONTINUE loads the newest save; with none, "NO SAVED GAMES" |
| load: slot 1 or 2, "checking", the three places, "load this?", errors (`0x8001A9EC`, table `0x800F1FA0`) | CONTINUE, card | the list of saves, one press loads |
| save: slot 1 or 2, "checking", "format?", "create a file?", the three places, "saving, do not remove" (engine state 12, table `0x800F1F64`) | SAVE in MISSION FAILED | the list of saves; a free place is NEW SAVE |
| save: "overwrite?" (`0x8001A178`) | choosing a used place | kept: REPLACE THIS SAVE?, NO first |
| save: no card, card full, write failed (`0x8001A8E8`) | a failure | COULD NOT SAVE, NO ROOM LEFT FOR A SAVE |
| PRESS START or X BUTTON | the title menu | gone |

`game/save/saved_games.*` reads the card's places, the autosave copies and the game in memory as one list, newest first;
`game/ui/saves_page.*` shows it; `game/ui/title_menu.*` adds LOAD GAME under CONTINUE when there is a save. The write is
the retail fill and write (`0x8001C07C`, `0x8001C4B4`), and the file keeps its format.

## Shown

2026-12-23 on the Ally, hidden, 16:9, sink 3840x2160, the card file read after each step:

- no save: three rows, CONTINUE says NO SAVED GAMES, back to the title;
- a save on the card: CONTINUE is selected and starts it; LOAD GAME lists it and starts it; back works;
- SAVE in MISSION FAILED: NEW SAVE takes the next free place and leaves the first; REPLACE with NO leaves the card
  byte-identical, with YES changes that place only; back leaves it identical; three used places offer no NEW SAVE;
- a card full of another game's files: NO ROOM LEFT FOR A SAVE;
- a stage clear (`stageclear`) autosaves without a question and leaves the card as it was; the list shows it first, with its
  stage, its time and AUTO, and it loads to stage select with the boss gone.

Not shown: COULD NOT SAVE (no write failure was forced).

## Left

- A save made before saves were timed has no date in the list.
- Neither the title menu nor the pause menu can quit to the desktop yet (0245, "The rest of the console").
- The title menu's OPTION opens the retail option screen, whose EXIT line still says PRESS START.
