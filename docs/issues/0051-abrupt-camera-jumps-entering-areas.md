---
id: 51
title: Abrupt camera jumps entering areas
status: open
created: 2026-12-03
updated: 2026-12-05
---

# 0051 — Abrupt camera jumps entering areas

User, 2026-12-03, Fedora (feedback report `20261203-195031-there-is-an-abrupt-camera-jump-while-getting-int`, Mega Man X4): an abrupt camera jump on entering this area, about half a minute before the report

User, 2026-12-03, Fedora (feedback report `20261203-200222-going-in-and-out-of-this-secret-area-causes-abru`, Mega Man X4): entering and leaving this secret area jumps the camera and changes the black bars; widening or narrowing the view should keep the centre and fade the bars (here, fade out the right bar on entry)

User, 2026-12-03, Fedora (feedback report `20261203-200513-again-camera-jump-then-after-camera-jump-vibrati`, Mega Man X4): a camera jump again, then a vibrating camera after it

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195031-there-is-an-abrupt-camera-jump-while-getting-int` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).
