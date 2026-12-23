#include "web_flicker.h"

#include "core.h"
#include "enhancements.h"
#include "player_object.h"

#include <algorithm>
#include <array>

namespace x4::web_flicker {
namespace {

// visual_objects 0x8013E510, 32 of 0x70 bytes; id 17 is a laid web, its animation table 0x800FF504.
constexpr std::uint32_t kVisualObjects = 0x8013E510u;
constexpr std::uint32_t kVisualObjectsEnd = kVisualObjects + 32u * 0x70u;
constexpr std::uint8_t kWebId = 17;
constexpr std::uint32_t kWebAnimations = 0x800FF504u;
// main's per-frame counter.
constexpr std::uint32_t kFieldCounter = 0x80141BD8u;
constexpr std::uint32_t kFieldsPerWeb = 20u;

// A loop's frames: its webs dim, bright and as a thick flash, and the knots alone.
struct Loop {
  std::array<std::uint8_t, 3> webs;
  std::uint8_t knots;
};
constexpr std::array<Loop, 2> kLoops{{{{0x6F, 0x71, 0x72}, 0x70}, {{0x73, 0x74, 0x75}, 0x76}}};
constexpr std::size_t kCalmWebs = 2; // the dim and the bright one

} // namespace

std::uint8_t shownFrame(Core &core, std::uint32_t object, std::uint8_t frame) {
  if (object < kVisualObjects || object >= kVisualObjectsEnd ||
      core.mem_r8(object + guest::PlayerOffsets::kId) != kWebId ||
      core.mem_r32(object + guest::PlayerOffsets::kAnimTable) != kWebAnimations || !enhancementOn(calmWebsCvar())) {
    return frame;
  }
  for (const Loop &loop : kLoops) {
    if (frame == loop.knots || std::find(loop.webs.begin(), loop.webs.end(), frame) != loop.webs.end()) {
      return loop.webs[core.mem_r32(kFieldCounter) / kFieldsPerWeb % kCalmWebs];
    }
  }
  return frame;
}

} // namespace x4::web_flicker
