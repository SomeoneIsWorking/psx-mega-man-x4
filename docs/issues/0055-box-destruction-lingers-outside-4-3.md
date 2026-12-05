---
id: 55
title: Box destruction lingers outside 4:3
status: open
created: 2026-12-03
updated: 2026-12-05
---

# 0055 — Box destruction lingers outside 4:3

User, 2026-12-03, Fedora (feedback report `20261203-195323-box-destruction-animation-glitches-box-visual-st`, Mega Man X4): "box destruction animation glitches (box visual stays for a bit) if you destroy it when it is outside the 4:3 area"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195323-box-destruction-animation-glitches-box-visual-st` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).
