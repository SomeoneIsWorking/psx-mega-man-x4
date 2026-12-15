#include "seen_world.h"

#include "core.h"
#include "debug/stage_warp.h"
#include "camera_layers.h"

#include <algorithm>

namespace x4::view_bounds {
namespace {

using camera_layers::kTile;

} // namespace

void SeenWorld::follow(Core &core) {
  const int stage = core.mem_r8(StageWarp::kEngine + StageWarp::kStageOffset);
  const int part = core.mem_r8(StageWarp::kEngine + StageWarp::kPartOffset);
  const int columns = camera_layers::mapWidth(core, 0) / kTile;
  const int rows = camera_layers::mapHeight(core, 0) / kTile;
  if (stage == stage_ && part == part_ && columns == columns_ && rows == rows_) {
    return;
  }
  stage_ = stage;
  part_ = part;
  columns_ = columns;
  rows_ = rows;
  tiles_.assign(static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows), false);
}

void SeenWorld::forget() {
  std::fill(tiles_.begin(), tiles_.end(), false);
}

void SeenWorld::mark(int x0, int x1, int y0, int y1) {
  const int c0 = std::max(0, x0 / kTile);
  const int c1 = std::min(columns_, (x1 + kTile - 1) / kTile);
  const int r0 = std::max(0, y0 / kTile);
  const int r1 = std::min(rows_, (y1 + kTile - 1) / kTile);
  for (int row = r0; row < r1; ++row) {
    for (int column = c0; column < c1; ++column) {
      tiles_[static_cast<std::size_t>(row) * static_cast<std::size_t>(columns_) + static_cast<std::size_t>(column)] = true;
    }
  }
}

bool SeenWorld::seen(int column, int row) const {
  return column >= 0 && column < columns_ && row >= 0 && row < rows_ &&
         tiles_[static_cast<std::size_t>(row) * static_cast<std::size_t>(columns_) + static_cast<std::size_t>(column)];
}

int SeenWorld::run(int from, int direction, int row) const {
  const int tileRow = row / kTile;
  if (direction < 0) {
    if (from <= 0) {
      return 0;
    }
    int column = (from - 1) / kTile;
    while (seen(column, tileRow)) {
      --column;
    }
    return std::max(0, from - (column + 1) * kTile);
  }
  int column = from / kTile;
  while (seen(column, tileRow)) {
    ++column;
  }
  return std::max(0, column * kTile - from);
}

void SeenWorld::save(psx::platform::BlobWriter &out) const {
  out.i32(stage_);
  out.i32(part_);
  out.i32(columns_);
  out.i32(rows_);
  for (std::size_t i = 0; i < tiles_.size(); i += 32) {
    std::uint32_t word = 0;
    for (std::size_t bit = 0; bit < 32 && i + bit < tiles_.size(); ++bit) {
      word |= static_cast<std::uint32_t>(tiles_[i + bit]) << bit;
    }
    out.u32(word);
  }
}

bool SeenWorld::load(psx::platform::BlobReader &in, std::string &error) {
  const int stage = in.i32();
  const int part = in.i32();
  const int columns = in.i32();
  const int rows = in.i32();
  if (!in.ok() || columns < 0 || rows < 0 || columns > 0x10000 || rows > 0x10000) {
    error = "x4 seen world: bad size";
    return false;
  }
  std::vector<bool> tiles(static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows), false);
  for (std::size_t i = 0; i < tiles.size(); i += 32) {
    const std::uint32_t word = in.u32();
    for (std::size_t bit = 0; bit < 32 && i + bit < tiles.size(); ++bit) {
      tiles[i + bit] = ((word >> bit) & 1u) != 0;
    }
  }
  if (!in.ok()) {
    error = "x4 seen world: the stream ends early";
    return false;
  }
  stage_ = stage;
  part_ = part;
  columns_ = columns;
  rows_ = rows;
  tiles_ = std::move(tiles);
  return true;
}

} // namespace x4::view_bounds
