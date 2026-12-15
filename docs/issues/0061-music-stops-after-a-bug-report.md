---
id: 61
title: Music stops after a bug report
status: resolved
created: 2026-11-12
updated: 2026-12-15
---

# 0061 — Music stops after a bug report

User, 2026-11-12, Fedora (feedback report `20261112-154150`, Mega Man X4): music stopped after a bug report

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261112-154150` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.


Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

## Resolution

Not reproduced on HEAD. The 2026-11-12 report states (read from their bytes) show the drive head frozen at LBA 209440
from the report before this one (`-154132`) through the last (`-154304`), 45 s of play: the stream stopped when
that report was taken and never resumed in that build. The 2026-12-03 states show the head moving on after each
report (216898, 217631, 219556 across `-194954`, `-195008`, `-195031`). On HEAD (`scratch/x4-reports/savestop.py`,
run `r3`) the machine-state save a report takes, made mid-song in the intro stage, leaves the stream running: the
GetlocP position keeps advancing and the `PSXPORT_WAV` capture carries music for the 33 s after the save. The
report form itself needs a shown window, so only its state save was exercised.
