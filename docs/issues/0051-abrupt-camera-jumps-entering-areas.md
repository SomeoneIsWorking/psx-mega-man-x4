---
id: 51
title: Abrupt camera jumps entering areas
status: open
created: 2026-12-03
updated: 2026-12-15
---

# 0051 — Abrupt camera jumps entering areas

User, 2026-12-03, Fedora (feedback report `20261203-195031`, Mega Man X4): an abrupt camera jump on entering this area, about half a minute before the report

User, 2026-12-03, Fedora (feedback report `20261203-200222`, Mega Man X4): entering and leaving this secret area jumps the camera and changes the black bars; widening or narrowing the view should keep the centre and fade the bars (here, fade out the right bar on entry)

User, 2026-12-03, Fedora (feedback report `20261203-200513`, Mega Man X4): a camera jump again, then a vibrating camera after it

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195031` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

2026-12-15: placed from the report RAM (0064): `20261203-200222` is Web Spider checkpoint 1 at X 2179 inside camera
bounds 1808..2224; `-195031` is Intro part 0 checkpoint 2 at X 4393, camera 4368; `-200513` Web Spider checkpoint 4
at X 5565. Not yet reproduced: none is a short walk from a warp point. Where to look: `view_bounds::nextView` steps
the view offset toward its target only while the room is wider than the wide view; when the bounds make the room
narrower (`lo > hi`), it takes the centred offset in the same frame, and the picture margins (the bars) change in
that frame too. The bars do not fade anywhere today.
