---
id: 0082
title: Infinite lives
status: done
created: 2026-12-23
---

# 0082 — Infinite lives

The user (2026-12-23): a mod for infinite lives. Lives add nothing to the game: a game over only sets the player back a
little and shows its screen.

A setting, off by default. With it on a death does not take a life, so the player returns to the checkpoint and the
game-over screen is never reached. The HUD's lives digit is not drawn, and what a 1-up gives instead is to be decided.
The count is `player_lives` in the engine object (mmx4 `include/obj.h`). Other games: psxport plan 0267.

## Done (2026-12-23)

`x4::lives` (`game/player/lives.*`) holds psxport's `SpareLife` around the respawn `0x800200D4`. The setting is in the
port's menu and the pause menu's OPTION page. The digit stays on the HUD and a 1-up still adds to it: a changed count is
kept when the setting goes off. Seen on the intro stage with 0 lives: two falls, two returns to READY; with the setting
off the first fall shows MISSION FAILED.
