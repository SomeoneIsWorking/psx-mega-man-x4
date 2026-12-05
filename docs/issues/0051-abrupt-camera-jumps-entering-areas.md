---
id: 51
title: Abrupt camera jumps entering areas
status: open
created: 2026-12-03
updated: 2026-12-05
---

# 0051 — Abrupt camera jumps entering areas

User, 2026-12-03, Fedora (feedback report `20261203-195031-there-is-an-abrupt-camera-jump-while-getting-int`, Mega Man X4): "there is an abrupt camera jump while getting into this area but I can't show it because I can't rewind to that point, it's about half a minute earlier or so"

User, 2026-12-03, Fedora (feedback report `20261203-200222-going-in-and-out-of-this-secret-area-causes-abru`, Mega Man X4): "going in and out of this secret area causes abrupt camera jumps and black bars changes, I think when we want to expand or narrow the viewport to hide and show areas, we can keep the center and just fade them in and out, like in this case we can fade-out the right black bar while getting in here"

User, 2026-12-03, Fedora (feedback report `20261203-200513-again-camera-jump-then-after-camera-jump-vibrati`, Mega Man X4): "again camera jump then after camera jump vibrating camera"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195031-there-is-an-abrupt-camera-jump-while-getting-int` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).
