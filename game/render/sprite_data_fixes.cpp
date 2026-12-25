// SPDX-License-Identifier: AGPL-3.0-or-later
#include "sprite_data_fixes.h"

#include "core.h"
#include "native_dispatch.h"
#include "player_object.h"
#include "resumable_guest_call.h"

#include <cstdint>

namespace x4::sprite_data_fixes {
namespace {

// The train's cannon (main object 38), as it starts.
constexpr std::uint32_t kStartCannon = 0x80060AC4u;
// Its flying hatch: one piece names tile 0xA8 of a set of 0x70, so another object's tile is drawn. The tile meant is
// the 0x70 below, which no frame of the set uses and which completes the hatch.
constexpr std::uint32_t kHatchFrame = 0x2Cu;
constexpr std::uint32_t kHatchPieces = 3u;
constexpr std::uint32_t kWrongPiece = 1u;
constexpr std::uint8_t kWrongTile = 0xA8u;
constexpr std::uint8_t kRightTile = 0x38u;

void startCannon(Core *core) {
  const std::uint32_t frames = core->mem_r32(core->r[4] + guest::PlayerOffsets::kFrameTable);
  const std::uint32_t entry = frames + kHatchFrame * 4u;
  const std::uint32_t tile = frames + (core->mem_r16(entry + 2u) + kWrongPiece) * 4u + 1u;
  if (core->mem_r16(entry) == kHatchPieces && core->mem_r8(tile) == kWrongTile) {
    core->mem_w8(tile, kRightTile);
  }
  psx::cpu::callOriginalResumingToReturn(*core, "sprite_data_fixes::startCannon original", kStartCannon, core->r[31]);
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kStartCannon, "sprite_data_fixes::startCannon", startCannon);
}

} // namespace x4::sprite_data_fixes
