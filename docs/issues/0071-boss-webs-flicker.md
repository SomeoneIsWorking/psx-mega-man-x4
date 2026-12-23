---
id: 71
title: Web Spider's webs flicker
status: resolved
created: 2026-12-22
updated: 2026-12-23
---

# 0071 — Web Spider's webs flicker

Player report `20261221-221609` (2026-12-21, Fedora, build 6047476, 16:9, 8x).

The webs in the Web Spider fight blink hard enough to be tiring. The reporter allows that retail does it too; wanted
is a calmer web either way.

## Resolution

Retail shows one of three webs for a frame and only its knots for the next. With `PSXPORT_X4_CALM_WEBS` (on by default,
"Calmer web flicker" in OPTIONS) the dim and the bright web take turns of 20 frames, with nothing between and without
the thick one. Only the drawn frame changes; damage and movement are retail's. Runs of 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, from the report's own state unless said otherwise.
