// SPDX-License-Identifier: AGPL-3.0-or-later
// map_continuation.h - a layer's map as the wide margins draw it: rock and walls that stop at an empty 256-pixel block
// beside the camera's bounds go on down through it. Retail never brings such a block into its window sideways, so the
// map leaves them empty wherever the camera cannot follow.
#pragma once

#include <cstdint>
#include <utility>
#include <vector>

class Core;

namespace x4::background {

class MapContinuation {
public:
  MapContinuation(Core &core, int layer);

  // The cell at (`column`, `row`) of the map, in tiles. In an empty block outside the camera's bounds, the cells above
  // it repeat downward when they fill their tiles to the block's edge; an edge with see-through pixels is a drawn end
  // and stays one.
  [[nodiscard]] std::uint16_t cell(int column, int row);

private:
  [[nodiscard]] std::uint8_t block(int column, int row) const;
  [[nodiscard]] std::uint16_t mapCell(int column, int row) const;
  // Whether every texel of `cell`'s tile is drawn.
  [[nodiscard]] bool opaque(std::uint16_t cell);

  Core &core_;
  int layer_;
  // The columns inside the camera's bounds, [first, last); all of them on a layer that does not stand on the world.
  int firstInside_;
  int lastInside_;
  std::vector<std::pair<std::uint16_t, bool>> opaque_;
};

} // namespace x4::background
