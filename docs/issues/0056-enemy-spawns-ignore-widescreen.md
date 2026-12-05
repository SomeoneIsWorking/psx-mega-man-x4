---
id: 56
title: Enemy spawns ignore widescreen
status: resolved
created: 2026-11-12
updated: 2026-12-05
---

# 0056 — Enemy spawns ignore widescreen

User, 2026-11-12, Fedora (feedback report `20261112-154237-enemy-spawns-need-to-account-for-widescreen`, Mega Man X4): "enemy spawns need to account for widescreen"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261112-154237-enemy-spawns-need-to-account-for-widescreen` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

## Resolution

Fixed the same day in `97a0346` (feat(widescreen): place and retire stage objects against the presented width):
`game/widescreen/activity_window.cpp` widens retail's placement and lifetime boxes to the presented margins, so an
enemy is placed before it enters a margin and retired where the wide view ends. Shown in issue 0044's RAM proof (a
placement at x `0x0E50` stays live at 16:9 where 4:3 retires it); its strips were later fixed for margin growth in
issue 0063. No later report repeats it.
