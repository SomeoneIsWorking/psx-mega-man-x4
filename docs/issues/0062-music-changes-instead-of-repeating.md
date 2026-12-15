---
id: 62
title: Music changes instead of repeating
status: resolved
created: 2026-12-03
updated: 2026-12-15
---

# 0062 — Music changes instead of repeating

User, 2026-12-03, Fedora (feedback report `20261203-194954`, Mega Man X4): music changes at its end instead of repeating

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-194954` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.


Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

## Cause

The XA music loop is retail's: the per-frame check `0x800168D8` reads `CdLastCom` `0x800E5BF4` (the command byte
`0x8011DD3D` that libcd's `CD_cw` `0x800E6E14` records), and only when that is ReadS `0x1B` or GetlocP `0x11` does it
fetch the drive position (GetlocP through `CdControlF`), compare it with the song's end `0x80139544` less 8 and
send the machine back to its seek state 5 at the song start `0x80139514`. ReadS, Setfilter, SeekL and Setmode are
served by the framework's stock libcd bodies (`music_cd`, `music_stream`, `cd_control_boundary`), and X4 bound
them with no work area, so `0x8011DD3D` kept an older command, GetlocP was never sent and the drive read on past
the song's last sector into the next song's sectors. The report's RAM shows it: position word `0x8013953C` 0
through the whole session, and the drive head at LBA 216898, past the intro song's end 216250 into the player
select music at 216254.

## Resolution

Fixed in the commit that resolves this issue (`fix(music)`): `x4::Runtime` gives its `StockLibcd` the measured
work area (Setloc bytes `0x8011DD38`, Setmode byte `0x8011DD3C`, command byte `0x8011DD3D`), so the stock bodies
record what `CD_cw` would. Shown on HEAD (`scratch/x4-reports/music.py`, run `m6`): in the intro stage the GetlocP
position climbs to 216237, then returns to 198538 (the song start) and playback continues; in the run's
`PSXPORT_WAV` capture the 10 s after the seek gap match the song's opening (envelope correlation 0.78 against
t = 10.4 s, the song start, 118 s earlier).
