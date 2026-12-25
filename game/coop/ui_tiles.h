// ui_tiles.h: 16 x 16 tiles of the counterpart's UI texture in VRAM the game leaves free. The HUD and every effect
// sprite read that texture (character archive member 1), and only player 1's is resident.
#pragma once

#include "arena_packets.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

class Core;

namespace x4::coop {

class Counterpart;

// A 4-bit texel place: a texture page (GP0 E1 bits 0-4) and u, v in it.
struct Texel {
  std::uint32_t page;
  std::uint32_t u;
  std::uint32_t v;
};

class UiTiles final {
public:
  // A new field: tiles no recent field drew may give way.
  void beginField() {
    ++field_;
  }
  // A stage load may reuse the area; the next draw uploads every tile again.
  void forget() {
    tiles_.clear();
  }
  // The copy of the tile whose first texel is `source`; nullopt when player 1's texture holds the same one there, or
  // when every copy is in use.
  std::optional<Texel> copyOf(Core &core, const Counterpart &counterpart, Texel source);
  // The walk draws the object pieces written since `before` with player 2's palette rows and tiles.
  void redirectPieces(Core &core, const Counterpart &counterpart, const arena::Positions &before);

private:
  struct Tile {
    std::int32_t x; // VRAM halfword and row
    std::int32_t y;
    std::uint64_t used; // the last field that drew it
  };
  std::vector<Tile> tiles_;
  std::uint64_t field_ = 0;
  bool fullReported_ = false;
};

} // namespace x4::coop
