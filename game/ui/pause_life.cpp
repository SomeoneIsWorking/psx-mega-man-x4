#include "pause_life.h"

#include "core.h"
#include "native_dispatch.h"
#include "player_object.h"
#include "resumable_guest_call.h"

#include <array>
#include <cstdint>

namespace x4::pause_life {
namespace {

// Draws the pause menu's 14 bars. The last one, life, has no corners in the table 0x800F1C18: they are written in when
// life reads above zero as a signed byte, else the bar takes those of whatever follows the table, the movie list.
constexpr std::uint32_t kDrawBars = 0x800179BCu;
constexpr std::uint32_t kLifeCorners = 0x800F1D04u;
constexpr std::uint32_t kCornerWords = 4u;
constexpr std::uint32_t kLife = guest::kPlayerAddress + guest::PlayerOffsets::kHitpoints;
// A hit the player's next update has yet to take; a paused game keeps it.
constexpr std::uint8_t kHitPending = 0x80u;

void drawBars(Core *core) {
  const std::uint8_t life = core->mem_r8(kLife);
  std::array<std::uint32_t, kCornerWords> after{};
  for (std::uint32_t word = 0; word < kCornerWords; ++word) {
    after[word] = core->mem_r32(kLifeCorners + word * 4u);
    core->mem_w32(kLifeCorners + word * 4u, 0u); // no life left: a bar without height
  }
  core->mem_w8(kLife, life & static_cast<std::uint8_t>(~kHitPending));
  psx::cpu::callOriginalResumingToReturn(*core, "pause_life::drawBars original", kDrawBars, core->r[31]);
  core->mem_w8(kLife, life);
  for (std::uint32_t word = 0; word < kCornerWords; ++word) {
    core->mem_w32(kLifeCorners + word * 4u, after[word]);
  }
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kDrawBars, "pause_life::drawBars", drawBars);
}

} // namespace x4::pause_life
