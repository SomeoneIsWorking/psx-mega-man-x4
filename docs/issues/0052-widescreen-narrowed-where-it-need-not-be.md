---
id: 52
title: Widescreen narrowed where it need not be
status: open
created: 2026-12-03
updated: 2026-12-15
---

# 0052 — Widescreen narrowed where it need not be

User, 2026-12-03, Fedora (feedback report `20261203-194839`, Mega Man X4): widescreen need not break here: widen the area and move the boss when it shoots orbs from the left

User, 2026-12-03, Fedora (feedback report `20261203-200622`, Mega Man X4): no black bars are needed here; the camera can stop sooner

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-194839` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

2026-12-15: placed from the report RAM (0064): `20261203-194839` is Intro part 0 checkpoint 1, X 3127, camera bounds
2976..2976 (a one-column boss room); `-200622` is Web Spider checkpoint 4, X 6133, camera fixed at 6048. In both the
room is narrower than the wide view, so the view centres on it and the sides past the room's map are pillarboxed.
Widening needs the boss rooms drawn past their bounds (and the Intro boss's left attack moved with them); not started.
