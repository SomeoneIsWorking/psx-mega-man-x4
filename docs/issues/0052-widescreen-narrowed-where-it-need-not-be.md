---
id: 52
title: Widescreen narrowed where it need not be
status: open
created: 2026-12-03
updated: 2026-12-05
---

# 0052 — Widescreen narrowed where it need not be

User, 2026-12-03, Fedora (feedback report `20261203-194839-there-is-no-reason-to-break-widescreen-here-you-c`, Mega Man X4): "There is no reason to break widescreen here, you can widen this area and reposition the boss when shooting orbs from the left"

User, 2026-12-03, Fedora (feedback report `20261203-200622-no-reason-to-add-black-bars-here-i-think-we-can-j`, Mega Man X4): "no reason to add black bars here I think we can just make leave the camera end sooner"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-194839-there-is-no-reason-to-break-widescreen-here-you-c` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).
