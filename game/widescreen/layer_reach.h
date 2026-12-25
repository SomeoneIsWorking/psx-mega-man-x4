// SPDX-License-Identifier: AGPL-3.0-or-later
// layer_reach.h - how far a camera layer's map is drawn beside the 4:3 window it stands in.
#pragma once

class Core;

namespace x4::camera_layers {

// Pixel columns [first, end) of a layer's map.
struct MapColumns {
  int first = 0;
  int end = 0;
};

// The columns around the window whose blocks are drawn in every block row the window fills from side to side. A layer
// whose window has no such row has its whole map.
MapColumns filledColumns(Core &core, int layer);

// Whether moving a layer's drawing from `from` to `to` columns off its place empties a cell of the window it filled: a
// block may be drawn in part only, so a layer can end inside its filled columns.
struct ShiftChange {
  int from = 0;
  int to = 0;
};
bool opensGap(Core &core, int layer, ShiftChange change);

// Whether the window of layer `layer`, which a stage object places, is a picture made for it: drawn from top to bottom
// along both its edges, with nothing beside them. Split Mushroom's stairs (3/0, 3/1) are such pictures, one for each
// step of their turn.
bool isScreenPicture(Core &core, int layer);

// The Memorial Hall's arena (9/0), where Colonel is fought: the floor from 672 to 1024 before a backdrop just as wide,
// layers 1 and 2 from 512 to 864, left of which its first block repeats. The view shows the arena whole and stands
// still.
bool inHallArena(Core &core);
// The view offset with the arena in its middle.
int hallViewOffset(int cameraX);
// The shift that keeps the backdrop on the arena's floor.
int hallBackdropShift(int cameraX, int scrollX);

} // namespace x4::camera_layers
