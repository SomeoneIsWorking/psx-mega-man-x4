---
id: 0082
title: Infinite lives
status: planned
created: 2026-12-23
---

# 0082 — Infinite lives

The user (2026-12-23): a mod for infinite lives. Lives add nothing to the game: a game over only sets the player back a
little and shows its screen.

A setting, off by default. With it on a death does not take a life, so the player returns to the checkpoint and the
game-over screen is never reached. The HUD's lives digit is not drawn, and what a 1-up gives instead is to be decided.
The count is `player_lives` in the engine object (mmx4 `include/obj.h`). Other games: psxport plan 0267.
