---
id: 77
title: Faster door transitions
status: done
created: 2026-12-22
updated: 2026-12-23
---

# 0077 — Faster door transitions

Asked for in player report `20261221-221931` (2026-12-21).

Passing a boss door takes a long time: the door opens, X is walked through, the camera follows, the door closes.
It should be quicker, on a player setting.

## Done

`PSXPORT_X4_FAST_DOORS`, on by default, "Faster doors" in OPTIONS. Runs of 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, from the report's own state unless said otherwise. From the door's touch to WARNING takes about 80
frames; with the setting off about 190. X ends where retail puts him.
