---
id: 61
title: Music stops after a bug report
status: open
created: 2026-11-12
updated: 2026-12-05
---

# 0061 — Music stops after a bug report

User, 2026-11-12, Fedora (feedback report `20261112-154150-music-stopped-after-bug-report`, Mega Man X4): "Music stopped after bug report"

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261112-154150-music-stopped-after-bug-report` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).
