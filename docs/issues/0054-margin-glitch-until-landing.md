---
id: 54
title: Margin glitch until landing
status: resolved
created: 2026-12-03
updated: 2026-12-15
---

# 0054 — Margin glitch until landing

User, 2026-12-03, Fedora (feedback report `20261203-195159`, Mega Man X4): the left box is spare space the camera can avoid; the right box is a glitch

User, 2026-12-03, Fedora (feedback report `20261203-195238`, Mega Man X4): the glitch goes away on landing

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195159` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

## Resolution (2026-12-15)

Reproduced with `warp 0/1/0` at 16:9: during READY a black rectangle of layer tiles sat under the fallen head and
went away on landing. Same cause as 0058:
The player's spawn (`FUN_80035240`) clears the follow byte (+0x44) of all three camera layers and its landing
(`FUN_800358A4`) sets all three again, so during READY the whole camera is held. `camera_layers::layerShift` read a
clear follow byte as a detached, screen-fixed layer and moved it by the full view offset (54 columns at a left
bound), so layers 1 and 2 stood 54 columns (mode 2) right of where they stand once the player lands.
Fix: a layer is detached only while layer 0 still follows; while the camera is held, every layer stands at its own
term of the held camera.

Proof: `warp 0/1/0`, the READY present and the present after landing now match, with no rectangle
(`scratch/x4-reports/runs/rw2/cmp.png`). The left box the user marked (black columns at the stage's left bound,
there before and after landing) is a separate defect and moves to 0053.
