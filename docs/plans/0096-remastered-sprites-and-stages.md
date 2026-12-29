---
id: 0096
title: Remastered sprites and stages, drawn at several times the original resolution
status: dropped
created: 2026-12-30
---

# 0096: Remastered sprites and stages

The user, 2026-12-30: asked whether X4 can be remastered, for example with sprites at twice the resolution.

## Dropped, 2026-12-30

The user saw the stills below and does not like the look. Art enlarged by a filter or a model is not wanted. A remaster would need sprites
drawn anew by hand, which nobody has offered. The original pixels stay; what can make them prettier is 0094 (lights and outlines).

## Trial, 2026-12-30

Three stills from the README, brought back to the game's own pixels and enlarged four times:

- A pixel-art filter (hq4x) changes little: the steps stay visible.
- A small trained model (`realesr-animevideov3`, BSD-3-Clause) gives clean curves on X, Zero, the sabre and the stage, and keeps the art's look. Faces and
  other parts a few pixels wide come out simplified. Snow and rubble become a little smooth.

Stills only: whether small details swim from one frame of an animation to the next is not known.

## Design

- **No enlarged art is shipped.** It comes from the player's disc, on the player's machine. The port brings the model, if it is used.
- **Whole pictures, never pieces.** A sprite frame is put together from tiles, and so is a stage. Enlarged apart they show seams, so an
  object's frame is enlarged as one picture, and a stage layer in overlapping blocks of its map.
- The sprite's edge is enlarged on its own, with the colours carried past it first, so no background colour bleeds into the outline.
- A frame's shape is enlarged once. Its palette may change while it stands (a hit, a charge, an armour), so either each palette's picture is kept or
  the result is a picture of palette positions; the trial decides.
- Drawn through psxport's `TextureReplacements` and `PackArt` (psxport 0319): made off the frame, kept on disk, the original shown until it is
  there. Making a stage's pictures at its load keeps play free of it.
- Motion, hit boxes and the in-betweens stay as they are. HUD and text have sharp drawing of their own. Movies are left alone.
- One row, off by default; part of Reimagined (psxport 0311). 

## Order

1. X's and Zero's running, sabre and charge frames enlarged and played beside the original: does it hold in motion, and at 2 or 4 times?
2. One stage and its enemies in the game. The user looks.
3. Every stage; the time it takes and the memory measured on the Ally.
