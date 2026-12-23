---
id: 80
title: GAME START crashed at the title menu
status: resolved
symptom: choosing GAME START ends the game with "ChangeTh refused invalid transfer to handle 0xFF000001"
state_items: [S013]
tags: [title-menu, threads]
created: 2026-12-23
updated: 2026-12-23
---

# 0080 — GAME START crashed at the title menu

Found by playing the v0.3.1 Windows package before it was published. v0.3.0 does not have it: LOAD GAME (plan 0078) brought it,
and that plan's checks chose CONTINUE and LOAD GAME but never GAME START.

GAME START (`MenuChosen`, `0x8001D9D0`, row 0) opens the next task and closes its own (`0x800127FC`), whose last act is a
`ChangeTh` to main that never returns. The overrides of `MenuChosen` and of the menu's frame (`0x8001D77C`) called their
originals as calls that do return, so the closed task was resumed, asked for another turn, and main then switched to its closed
handle.

## Fix

Both call `psx::cpu::callOriginalOrPropagate`: the end of the task's turn passes through them and nothing runs after it. An
override of a function that can reach `0x800127FC` must do the same. No other one can: `MenuChosen` is the only owned function
among its direct and indirect callers in the decomp's source, and the menu's frame reaches it through a table.

## Shown

Hidden, on Linux, from boot to the title menu and GAME START: the v0.3.1 package's program crashes, the fixed build goes on to
the player select.
