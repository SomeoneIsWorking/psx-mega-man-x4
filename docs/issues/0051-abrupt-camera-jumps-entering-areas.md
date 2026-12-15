---
id: 51
title: Abrupt camera jumps entering areas
status: resolved
created: 2026-12-03
updated: 2026-12-15
---

# 0051 — Abrupt camera jumps entering areas

User, 2026-12-03, Fedora (feedback report `20261203-195031`, Mega Man X4): an abrupt camera jump on entering this area, about half a minute before the report

User, 2026-12-03, Fedora (feedback report `20261203-200222`, Mega Man X4): entering and leaving this secret area jumps the camera and changes the black bars; widening or narrowing the view should keep the centre and fade the bars (here, fade out the right bar on entry)

User, 2026-12-03, Fedora (feedback report `20261203-200513`, Mega Man X4): a camera jump again, then a vibrating camera after it

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195031` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

2026-12-15: placed from the report RAM (0064): `20261203-200222` is Web Spider checkpoint 1 at X 2179 inside camera
bounds 1808..2224; `-195031` is Intro part 0 checkpoint 2 at X 4393, camera 4368; `-200513` Web Spider checkpoint 4
at X 5565.

Cause: `view_bounds::nextView` took the centred offset in the frame the camera bounds changed (the guest moves its
bounds toward targets that many object functions write, FUN_80028690), and the bars, the undrawn columns past the
bounds, changed in that frame too. Reproduced with `warp 0/0/2` and a walk into the Intro arena: the left bound
snaps 3280 to 4368 at camera 4368 and the view offset jumps 0 to 54 in one frame (`scratch/x4-reports2/runs/i3`).

Fix: the view reaches past the bounds over world it has already shown (`SeenWorld`, layer-0 tiles per stage part),
eases toward the split nearest the centre by at most the guest's bound step (+0x47) beyond the camera's own motion
and never against it, and a bar that must open or close fades over 31 frames (`SideVeil`, a B-F rectangle inserted
after the frame's last OT node). Gameplay placement keeps to the bounds (`roomMargins`).

Proof, 3840x2160 sink, ires 0, fps60: Intro arena (`runs/a4`, same walk): across the lock (camera 4364 to 4368)
the offset stays 0 and the seen corridor fills the left side; no bars (`a4/sheet.png`). Secret area (`runs/sec6`,
`warp 1/0/1`, `stand 2179 1179`): the bounds open to 1808..2224, the offset eases 2, 4, ... 12 with no jump and the
right bar fades out over 31 frames (`sec6/sheet.png`). `-200513` was not reached directly (a wall at X 5717 stops
the walk from checkpoint 4); it runs through the same owner.

The view's state section went to version 4 and still reads version 3 (0064, psxport 0233).
