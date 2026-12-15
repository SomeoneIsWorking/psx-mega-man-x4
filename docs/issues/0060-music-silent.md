---
id: 60
title: Music silent
status: resolved
created: 2026-11-12
updated: 2026-12-15
---

# 0060 — Music silent

User, 2026-11-12, Fedora (feedback report `20261112-153928`, Mega Man X4): music does not play

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261112-153928` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.


Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

## Resolution

Not reproduced on HEAD. The report's RAM (read from its `state.bin` bytes, not loaded) is the player select with the
music machine streaming song `0x98` channel 4 (state 2), but the drive head is still at that song's first sector,
LBA 216254: the stream had not advanced at all in that build. Its sibling report `-153854` shows the title song stuck
two sectors in. On HEAD (`scratch/x4-reports/playersel.py`, run `s1`) the player select's head advances from
216254 at the drive rate and the `PSXPORT_WAV` capture carries music from the screen's first seconds on (RMS about
3000-4000 per half second). The music also no longer runs off the song's end (0062), which a longer stay on the
screen would have reached.
