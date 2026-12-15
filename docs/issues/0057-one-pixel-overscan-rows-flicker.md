---
id: 57
title: One-pixel overscan rows flicker
status: resolved
created: 2026-12-03
updated: 2026-12-15
---

# 0057 — One-pixel overscan rows flicker

User, 2026-12-03, Fedora (feedback report `20261203-195748`, Mega Man X4): a one-pixel overscan row at top and bottom shows flickering sprites

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195748` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.


Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

Reproduced on HEAD 2026-12-15 (`scratch/x4-reports/edges.py`, run `e1`, intro stage): every other present the
picture's last native line is black (rows 2151-2159 of the 3840x2160 present), the other present shows it; the
report's last-second clip `motion.png` alternates the same way. `disp` gives the cause's shape: the buffer at VRAM
y 240 is scanned out as 320x239, the one at y 0 as 320x240.

## Cause

The DISPENV of that buffer (`0x80166C10`) carries screen offset (-1, -1). Retail never writes it: the movie player
`0x800182E8`/`0x80018000` backs the two display environments up at `0x801395A8` through the display init
`0x800185F8` and restores them after the movie. The native movie start-up `x4::stream_startup` (`0x80018788`)
kept the retail frame counter at `0x801395B0`, but retail's is `0x80139610` (`DAT_80139610 = 0`, then `- 1` after the
first frame); `0x801395B0` is the backup's screen rect, so every movie left -1 in it and the restore put it into the
live DISPENV, starting that buffer's display one line early.

## Resolution

Fixed in the commit that resolves this issue (`fix(movie)`): the counter is `0x80139610`. Run `d2` on the same
route: both buffers scan out 320x240 and all four consecutive presents fill rows 0-2159.
