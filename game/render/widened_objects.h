// SPDX-License-Identifier: AGPL-3.0-or-later
// widened_objects.h - objects the widened box admits but the retail box culls; they are drawn, never simulated.
#pragma once

#include "visibility_cull.h"

#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

class Core;

namespace x4::cull {

// Object header shared by every pool: `active` byte +0 and `id` byte +1 (the update dispatch index).
inline constexpr std::uint32_t kObjectActiveOffset = 0x00u;
inline constexpr std::uint32_t kObjectIdOffset = 0x01u;

// A pool updater and the objects it runs: each live object unless the stage halt (for the pools gated by it) or
// the pool's freeze byte stops it; a frozen pool still runs objects whose active byte has bit 3 set.
struct UpdatePool {
  std::uint32_t updater;
  std::uint32_t first;
  std::uint32_t end;
  std::uint32_t stride;
  std::uint32_t freeze; // 0: the pool has none
  bool halted;          // also stopped by kStageHalt
};

inline constexpr std::uint32_t kStageHalt = 0x80141984u;
inline constexpr std::uint8_t kRunsWhileFrozen = 0x08u;

// Measured from the updaters' loops (update_*_objects in the mmx4 symbol map).
inline constexpr std::array<UpdatePool, 10> kUpdatePools{{
    {0x80021234u, 0x8013BED0u, 0x8013DC10u, 0x9Cu, 0x801721D2u, true},  // main
    {0x80021340u, 0x801406F8u, 0x801410B8u, 0x9Cu, 0x801721D1u, true},  // weapon
    {0x8002144Cu, 0x8013F328u, 0x801406A8u, 0x9Cu, 0x801721D3u, true},  // shot
    {0x80021558u, 0x8013E510u, 0x8013F310u, 0x70u, 0x801721D4u, false}, // visual
    {0x8002166Cu, 0x80142F98u, 0x80143598u, 0x30u, 0x801721D5u, false}, // effect
    {0x8002174Cu, 0x80165A30u, 0x80166BB0u, 0x8Cu, 0x801721D6u, true},  // item
    {0x80021858u, 0x80173CA0u, 0x801754A0u, 0x60u, 0x801721D7u, false}, // misc
    {0x8002196Cu, 0x801410C0u, 0x80141840u, 0x60u, 0u, false},          // unk
    {0x80021A20u, 0x801435B0u, 0x801441B0u, 0x60u, 0x801721D8u, false}, // quad
    {0x80021B34u, 0x80169CB8u, 0x80169D78u, 0x30u, 0x801721D9u, false}, // layer
}};

// Gameplay reads the retail on_screen byte; only the draw pass sees the raised one.
class WidenedObjects {
public:
  // Before `pool`'s updater: forgets the objects it is about to run, so only those whose update still calls a
  // cull site are drawn (an object hiding itself, as a destroyed box does, writes on_screen 0 and stops culling).
  void beginUpdate(Core &core, const UpdatePool &pool);

  // Called by each flag-writing cull site with both verdicts; keeps the entry only for a widened-only object.
  void record(Core &core, std::uint32_t object, bool retailOnScreen, bool widenedOnScreen);

  // Raises on_screen to 1 on every recorded object that is still live and retail-culled; returns them.
  std::vector<std::uint32_t> raise(Core &core) const;

  // Puts the retail value back on the objects raise() returned.
  static void lower(Core &core, const std::vector<std::uint32_t> &raised);

  std::size_t size() const {
    return idByObject_.size();
  }

private:
  // object address -> id byte when recorded, so a reused slot does not inherit the entry.
  std::unordered_map<std::uint32_t, std::uint8_t> idByObject_;
};

} // namespace x4::cull
