---
id: 53
title: Wide margins show unfinished or black level areas
status: open
created: 2026-11-12
updated: 2026-12-15
---

# 0053 — Wide margins show unfinished or black level areas

User, 2026-11-12, Fedora (feedback report `20261112-154058`, Mega Man X4): move him left so this does not show

User, 2026-11-12, Fedora (feedback report `20261112-154132`, Mega Man X4): the margins are wrong

User, 2026-11-12, Fedora (feedback report `20261112-154209`, Mega Man X4): the margins are wrong again

User, 2026-11-12, Fedora (feedback report `20261112-153948`, Mega Man X4): keep the camera from showing this part

User, 2026-11-12, Fedora (feedback report `20261112-154304`, Mega Man X4): again, keep the camera from showing this part, or draw the area behind it

User, 2026-12-03, Fedora (feedback report `20261203-195159`, Mega Man X4): the left box is spare space the camera can avoid; the right box is a glitch

User, 2026-12-03, Fedora (feedback report `20261203-195924`, Mega Man X4): extend the background over this area or hide it

User, 2026-12-03, Fedora (feedback report `20261203-200052`, Mega Man X4): fixed on landing, but this area stays black

User, 2026-12-03, Fedora (feedback report `20261203-200113`, Mega Man X4): asks again why this happens

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261112-154058` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Note, 2026-12-05: reports `20261112-153948`, `-154132` and `-154209` were fixed under issue 0044 (view
bounds `2f699c7`/`edc8d3a`/`5d3c9ac`, margin arena `370356e`), shown there on their pads. Still open: `-154058`,
`-154304` and the 2026-12-03 reports.

Transcripts, 2026-12-05: for the reports still open, no user word since they were filed and no fix attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

2026-12-15, from 0054: at the left bound of Intro part 1 (`warp 0/1/0`, camera 0, view offset 54), about 27 native
columns at the left of the 16:9 picture stay black before and after landing. The user called it space the camera
can avoid. Not yet traced.
