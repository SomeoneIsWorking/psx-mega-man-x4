---
id: 50
title: Camera vibrates while moving
status: open
created: 2026-11-12
updated: 2026-12-05
---

# 0050 — Camera vibrates while moving

User, 2026-11-12, Fedora (feedback report `20261112-153854-screen-juddering-vibrating-interlacing`, Mega Man X4): "screen juddering (vibrating/interlacing)"

User, 2026-12-03, Fedora (feedback report `20261203-194750-left-part-has-black-area-and-camera-vibrates-whi`, Mega Man X4): "Left part has black area and camera vibrates while moving"

User, 2026-12-03, Fedora (feedback report `20261203-200340-camera-vibrates-while-walking-but-most-likely-th`, Mega Man X4): "camera vibrates while walking but most likely the same bug I filed before"

User, 2026-12-03, Fedora (feedback report `20261203-200513-again-camera-jump-then-after-camera-jump-vibrati`, Mega Man X4): "again camera jump then after camera jump vibrating camera"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261112-153854-screen-juddering-vibrating-interlacing` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Note, 2026-12-05: the 2026-11-12 report predates 0044's host view camera (`edc8d3a`), which fixed the margin
judder measured there; the three 2026-12-03 reports post-date it, so the vibration is not that one.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).
