---
id: 52
title: Widescreen narrowed where it need not be
status: resolved
created: 2026-12-03
updated: 2026-12-16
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

2026-12-16: `-200622` reached. The wall at X 5717 is the shaft's side: the room is at the top (report RAM: X 6133,
Y 427, camera 6048,256). `warp 1/0/4`, `stand 5700 427` and a walk right: the bounds go 5376..5584 to 5943..6048 to
6048..6048, as in the report (`scratch/x4-0052/runs/d4`). There the view stands at offset -54, view 108|0, no veil:
the whole widening goes left over the corridor already walked, and the right side ends at the window's own edge (the
waterfall the 4:3 picture shows), so nothing past the room is shown and there are no bars (`d4/b_s.png`).

That is the user's "make the camera end sooner", and it is the rule `view_bounds::nextView` has had since c3bb272:
past each camera bound (layer 0's clamp window, FUN_80028BF0, moved toward its targets by FUN_80028690 at +0x47 per
frame) the view reaches only over the layer-0 tiles a frame already drew (`SeenWorld`); `split` keeps the window
centred when both sides reach the margin and otherwise moves the view toward the side that reaches, so a room
narrower than the view stops the view sooner on its unseen side instead of barring it. A side gets a bar only when
the two reaches together are narrower than the widening. The unseen map past a bound is not shown: the bounds are
what hides secrets and unbuilt edges (0051's secret area), and the drawn world is the only art the RAM proves.
Gameplay objects are not moved.

Resolved by c3bb272; shown 2026-12-16 on this report's room (`runs/d4`) and on the Intro boss room (`runs/e3`, 0053).
