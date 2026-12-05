---
id: 54
title: Margin glitch until landing
status: open
created: 2026-12-03
updated: 2026-12-05
---

# 0054 — Margin glitch until landing

User, 2026-12-03, Fedora (feedback report `20261203-195159-box-on-the-left-is-just-extra-space-you-can-just`, Mega Man X4): "box on the left is just extra space, you can just move the camera so it doesn't show that area but box on the right is a glitch"

User, 2026-12-03, Fedora (feedback report `20261203-195238-the-glitch-disappears-after-landing`, Mega Man X4): "the glitch disappears after landing"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195159-box-on-the-left-is-just-extra-space-you-can-just` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).
