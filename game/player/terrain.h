// SPDX-License-Identifier: AGPL-3.0-or-later
// terrain.h — the stage map as the player's body meets it: floors, walls and spikes by world pixel (0x8002D724).
#pragma once

#include <cstdint>

class Core;

namespace x4 {

struct WorldPoint {
  int x = 0;
  int y = 0;
};

// An object's terrain box (its +0x68): the centre's offset from its position, and the half sizes.
struct TerrainBox {
  int offsetX = 0;
  int offsetY = 0;
  int halfWidth = 0;
  int halfHeight = 0;

  // Empty for an object without one.
  static TerrainBox of(Core &core, std::uint32_t object);
  // The first pixel row under an object at `y`.
  [[nodiscard]] int feet(int y) const {
    return y + offsetY + halfHeight;
  }
};

class Terrain final {
public:
  explicit Terrain(Core &core) : core_(core) {}

  // Something to stand on: rock, a one-way floor or a slope.
  [[nodiscard]] bool floor(WorldPoint point) const;
  [[nodiscard]] bool solid(WorldPoint point) const;
  [[nodiscard]] bool deadly(WorldPoint point) const;
  // Whether a body can be left standing at `point`: floor under it and to both sides, nothing in its box, no spikes
  // near its feet.
  [[nodiscard]] bool standable(WorldPoint point, const TerrainBox &box) const;

private:
  // The tile's collision attribute; 0 outside the map.
  [[nodiscard]] std::uint8_t attribute(WorldPoint point) const;

  Core &core_;
};

} // namespace x4
