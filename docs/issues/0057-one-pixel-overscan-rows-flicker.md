---
id: 57
title: One-pixel overscan rows flicker
status: open
created: 2026-12-03
updated: 2026-12-05
---

# 0057 — One-pixel overscan rows flicker

User, 2026-12-03, Fedora (feedback report `20261203-195748-i-think-there-is-1px-overscan-on-top-and-bottom-f`, Mega Man X4): "I think there is 1px overscan on top and bottom, flickering sprites there"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195748-i-think-there-is-1px-overscan-on-top-and-bottom-f` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).
