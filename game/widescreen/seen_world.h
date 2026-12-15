// seen_world.h - the stage world the player has been shown, so a wide view may show it again past a camera bound.
#pragma once

#include "blob_codec.h"

#include <cstdint>
#include <string>
#include <vector>

class Core;

namespace x4::view_bounds {

// Layer 0's 16-pixel tiles of the running stage part that a frame drew. A camera bound hides what the player has not
// reached (a secret, an unfinished edge); what a frame already showed is no such place.
class SeenWorld {
public:
  // Starts over unless the running stage part (engine +0xC, +0xD) and its layer-0 map are the ones seen.
  void follow(Core &core);
  void forget();
  // World columns [x0, x1) and rows [y0, y1) were drawn.
  void mark(int x0, int x1, int y0, int y1);
  // How far the seen tiles of world row `row` run on from world column `from` leftward (`direction` -1, from
  // column `from - 1`) or rightward (+1, from column `from`), in columns.
  int run(int from, int direction, int row) const;

  void save(psx::platform::BlobWriter &out) const;
  bool load(psx::platform::BlobReader &in, std::string &error);

private:
  bool seen(int column, int row) const;

  int stage_ = -1;
  int part_ = -1;
  int columns_ = 0;
  int rows_ = 0;
  std::vector<bool> tiles_;
};

} // namespace x4::view_bounds
