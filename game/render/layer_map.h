// SPDX-License-Identifier: AGPL-3.0-or-later
// layer_map.h - a camera layer's map as FUN_80027344 reads it: a map of 256-pixel blocks, each a page of 16 x 16 cells.
#pragma once

#include <cstdint>

class Core;

namespace x4::background {

class LayerMap {
public:
  static constexpr int kBlock = 256;

  LayerMap(Core &core, int layer);

  int blockColumns() const {
    return blockColumns_;
  }
  int blockRows() const {
    return blockRows_;
  }
  // The block of map block (`column`, `row`); 0 is empty, and so is everything off the map. Where the retail view never
  // comes, a map may name blocks past its pool, which the attribute table follows: those are empty too.
  [[nodiscard]] std::uint8_t block(int column, int row) const;
  // The cell at (`column`, `row`), in tiles.
  [[nodiscard]] std::uint16_t cell(int column, int row) const;

private:
  Core &core_;
  std::uint32_t blocks_;
  int blockColumns_;
  int blockRows_;
};

} // namespace x4::background
