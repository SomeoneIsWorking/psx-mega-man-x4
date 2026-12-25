---
id: 37
title: The record-path 16:9 picture is verified only on stage 1
status: resolved
symptom: Stage 1 shows widened background, objects and HUD at 16:9; fades over content, other stages and 21:9 are unmeasured
tags: widescreen,record,evidence
state_items: S006
created: 2026-10-07
updated: 2026-12-25
---

## What is measured

X4 presents on psxport's record path. At 16:9 the framework plan keeps OFX 160 and RECT.w 320, the
seven cull sites widen by 54, and the record canvas is 428x240 (1284x720 at 3x). Headless runs,
`PSXPORT_SHOT_AT`, artifacts under `scratch/record/`:

- `y43` / `y169` (record, 4:3 / 16:9) against `yg43` / `yg169` (`PSXPORT_RENDER_PATH=gte`), presents
  1281, 1284, 1287, 1290. 1284-1290: the 16:9 record picture is the 4:3 picture centred with 162
  black host columns each side, pixel-identical to the GTE-path 16:9 capture scaled 3x, and its centre
  is pixel-identical to the 4:3 record picture. 1281 (the first fade-in step): record shows the faint
  field the device drew (`recordcheck` mismatched=0); the GTE path showed black.
- Every 15-bit present in 1,500 presents (264 of them) has `recordcheck` mismatched=0 at 4:3 and 16:9.

The title field is a 320-wide guest primitive, not a buffer-wide fill, so the margins stay black by
design.

## What is not measured

- Margin content from widened 3D or culled-in objects: no reachable frame draws any.
- HUD placement: no HUD is reachable. The record path does not move guest 2D; a HUD element that must
  anchor to the 16:9 edges needs a title producer.
- The title menu and the white logo quad (`title_quad`, authored 320 wide).
- 2D background layers at the margins in gameplay: if the stage BG draws only the 320-column window,
  the margins will show partial tiles or black.

## Blockers

The post-movie park (S002, issues 0028/0029/0036) and XA BGM holding the title at 4:3 with its draw
prefix skipped (`docs/issues/0038`).

## Next falsifier

Once a gameplay field is reachable by a title debug option, matched `PSXPORT_SHOT_AT` captures at 4:3
and 16:9 on the record path: the 16:9 centre must equal the 4:3 picture and the margins must show the
widened scene.

## Stage 1, 2026-10-10

Measured on the record path at `ires=1` with the player row on 16:9, headless, the first stage reached by
the pad-tap route (`scratch/x4-widescreen/`). Before: the margins were black. Two defects were behind it:

- The title drew nothing there: the background pass (`0x80026648`) draws 21 tile columns and the retail cull
  hides the objects past the 4:3 edge. Fixed in `game/render/background_tiles.*` and `cull_overrides.*`.
- psxport's `RecordRasterizer::showCanvas` retired the other buffer's canvas whenever the two display
  buffers differed in height (X4 alternates `(0,0,320,240)` and `(0,240,320,479)`), so a record drawing the
  buffer being shown next never reached a canvas. Fixed by `canvasSurvives` in `record_raster_setup.*`,
  tested in `tests/test_record_raster.cpp`.

Now: both margins show background tiles and objects, the life gauge sits on the left edge, 4:3 stays
recordcheck mismatched=0 (3,477 presents through the stage), and the gameplay blocks match 4:3 byte for byte.

## Still unmeasured

- Stages after the first, boss gauges on the right edge, 21:9 (the ring caps the margin at 80 px).
- The title menu and the white logo quad.

## Fades, 2026-11-17

Measured: the stage fade-in after `warp 1/0/0` at 16:9 (`ires=0`, sink 3840x2160, presents 1209-1245) darkens the
margins with the centre at every step; the column luminance profile has no step at the 4:3 edge
(`scratch/gaps/fade-before/`). The fade is the task `0x80012A3C`'s subtractive 320x240 tile.

Transcripts, 2026-12-05: the last work in the session transcripts is the 2026-11-17 fade measurement above; stages after the first, 21:9 and the title menu were never measured, and the same agent saw the Hunter H.Q. briefing presented pillarboxed 4:3 at 16:9 without working it.

## Every stage, 2026-12-25

One picture per 300 columns of every part of stages 0 to 12 at 16:9, both hunters, with the boss rooms. The picture is right except
in the places issue 0093 fixes. A room exactly one 4:3 screen wide (3/1, 7/1, 12/0) keeps black bars: there is nothing beside it.
