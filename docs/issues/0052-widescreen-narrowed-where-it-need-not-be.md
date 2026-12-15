---
id: 52
title: Widescreen narrowed where it need not be
status: open
created: 2026-12-03
updated: 2026-12-15
---

# 0052 — Widescreen narrowed where it need not be

User, 2026-12-03, Fedora (feedback report `20261203-194839`, Mega Man X4): widescreen need not break here: widen the area and move the boss when it shoots orbs from the left

User, 2026-12-03, Fedora (feedback report `20261203-200622`, Mega Man X4): no black bars are needed here; the camera can stop sooner

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-194839` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

2026-12-15: placed from the report RAM (0064): `20261203-194839` is Intro part 0 checkpoint 1, X 3127, camera bounds
2976..2976 (a one-column boss room); `-200622` is Web Spider checkpoint 4, X 6133, camera fixed at 6048.

The level data has no art laid out past those bounds for the room itself, but the approach the player walked in
through is real map. With the 0051 change the view reaches past the bounds over world already shown: Intro mid-boss
(`scratch/x4-reports2/runs/mb3`, `warp 0/0/1`, `stand 2800 427`, walk to X 3128) locks at 2976..2976 and shows full
16:9, offset -54, the seen approach on the left, no bars (`mb2/room_s.png`); the left side the orbs come from is in
view. Web Spider checkpoint 4 (`runs/s5`, bounds 5376..5584) also shows no bars.

Still open: `-200622` was not reached (a wall at X 5717 stops the walk), so its unseen right side is not shown; the
user's other route there, stopping the camera sooner, is not done. The boss is not moved: that is a gameplay change.
