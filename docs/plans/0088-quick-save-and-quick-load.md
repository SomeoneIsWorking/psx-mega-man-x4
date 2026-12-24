---
id: "0088"
title: Quick save and quick load
status: done
state_items: S017
created: 2026-12-24
---

# 0088 — Quick save and quick load

psxport `docs/plans/0288-speed-up-and-save-states.md`, this game's part.

- `Runtime::quickSaves()` turns it on: F5 and F9, and a Saves page in the port's menu that also holds the older quick save, the undo and the
  three autosave backups. `Runtime::quickSaveReady` refuses while the port's own list of saves stands on the screen.
- Esc in play now stops the game behind the menu (psxport `MenuPause`).

## Seen, 2026-12-24

Hidden runs on the Ally:

- saved on the title and in the intro stage, moved on and loaded: back at the same place, and the game goes on; the same from the Saves page,
  from another stage, and from a fresh start of the program during the movie;
- Esc in play and over the pause menu: the stage stands still behind the menu, whose eight rows fit.
