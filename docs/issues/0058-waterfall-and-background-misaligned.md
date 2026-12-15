---
id: 58
title: Waterfall and background misaligned
status: resolved
created: 2026-12-03
updated: 2026-12-15
---

# 0058 — Waterfall and background misaligned

User, 2026-12-03, Fedora (feedback report `20261203-195947`, Mega Man X4): the waterfall and background are misaligned and belong further left

## Reproduction

The report folders (`~/.config/megamanx4/bug-reports/20261203-195947` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Transcripts, 2026-12-05: no user word on it since it was filed, and no fix was attempted: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30, which landed 0059 and 0063) lists it as still open and unreproduced, since no report state loads on HEAD (0064).

## Resolution (2026-12-15)

The report is Web Spider part 0 checkpoint 0 during READY; its RAM has all three layers' follow bytes clear.
The player's spawn (`FUN_80035240`) clears the follow byte (+0x44) of all three camera layers and its landing
(`FUN_800358A4`) sets all three again, so during READY the whole camera is held. `camera_layers::layerShift` read a
clear follow byte as a detached, screen-fixed layer and moved it by the full view offset (54 columns at a left
bound), so layers 1 and 2 stood 54 columns (mode 2) right of where they stand once the player lands.
Fix: a layer is detached only while layer 0 still follows; while the camera is held, every layer stands at its own
term of the held camera.

Proof: `warp 1/0/0`, 16:9, ires 0, sink 3840x2160: the READY present and the present after landing now show the
water block and waterfall at the same place against the cliff (`scratch/x4-reports/runs/rw1/cmp.png`); the report
had them 54 columns right during READY.
