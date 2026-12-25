---
id: 93
title: Black gaps and loose enemies beside the old screen edge in some places
status: resolved
symptom: in widescreen, Split Mushroom's stairs show enemies in the black bars and the life bar jumps; black columns at the start of 10/0 and 11/1 and high in 1/1
state_items: [S006]
tags: [widescreen, background]
created: 2026-12-25
updated: 2026-12-25
---

# 0093: Black gaps and loose enemies beside the old screen edge

Found by a scan of every stage at 16:9.

- Stairs of 3/0 and 3/1: the backdrop is a picture made for the 4:3 screen, one per step of the turn, and the wide view did not
  know that it ends there. Now such a picture (`camera_layers::isScreenPicture`) limits the view, so enemies stop at its edge and
  the life bar stands inside it.
- 10/0, 11/1, 1/1: a slower backdrop starts or ends inside its map, and the view was held only to the map's end. Now it is held to
  the drawn blocks (`camera_layers::filledColumns`).
- 9/0, the fight with Colonel: the hall's picture is 352 columns wide, and the wide view showed a piece of it again on the left and
  a black strip on the right. The view now shows the arena whole, with small bars, and stands still.
- 11/1: the machine arm behind the hole is a row of pictures, and the first one stands at the map's edge, which opened and closed a
  black bar on the left as the arm moved. A layer the stage places no longer narrows the view by its place in the map.

Looked at and not defects: 12/1's entries 1 to 6 are scenery the last fight switches to, no places to start from; the endless draw
list of 1/0 above the river needs a teleport into unfinished map.
