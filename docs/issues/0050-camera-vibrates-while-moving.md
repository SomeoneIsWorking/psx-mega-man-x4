---
id: 50
title: Camera vibrates while moving
status: resolved
created: 2026-11-12
updated: 2026-12-15
---

# 0050 — Camera vibrates while moving

User, 2026-11-12, Fedora (feedback report `20261112-153854`, Mega Man X4): the screen judders (vibrates, looks interlaced)

User, 2026-12-03, Fedora (feedback report `20261203-194750`, Mega Man X4): the left side has a black area and the camera vibrates while moving

User, 2026-12-03, Fedora (feedback report `20261203-200340`, Mega Man X4): the camera vibrates while walking, likely the earlier report

User, 2026-12-03, Fedora (feedback report `20261203-200513`, Mega Man X4): a camera jump again, then a vibrating camera after it

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261112-153854` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Note, 2026-12-05: the 2026-11-12 report predates 0044's host view camera (`edc8d3a`), which fixed the margin
judder measured there; the three 2026-12-03 reports post-date it, so the vibration is not that one.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

## Resolution (2026-12-15)

Same cause as 0057, fixed by `8395253`. All four reports' RAM (`20261112-153854`, `20261203-194750`, `-200340`,
`-200513`, and `-200622` too) hold the second DISPENV (0x80166C10) with screen rect (-1,-1): the native movie
start-up had written its frame counter over the display backup, which the movie player restored afterwards. The
buffer at y 240 was then scanned out one line up and one line short, so every other present moved the whole
picture by a native line while walking: the vibrating, interlaced look. With `8395253` both buffers keep screen
(0,0) 320x240 (0057's proof, run d2), and a walk from the left bound of `warp 0/1/0` and `warp 1/0/0` moves the
view 2 columns a frame with no step back (`x4-view` log, `scratch/x4-reports/runs/ew1`, `ew2`). The camera jump
in `-200513` is 0051.
