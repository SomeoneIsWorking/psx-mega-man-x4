#include "menu_backdrop.h"

#include "core.h"
#include "draw_info.h"
#include "native_dispatch.h"
#include "ordering_table.h"
#include "resumable_guest_call.h"

#include "runtime/session.h"

#include <array>
#include <cstdint>
#include <vector>

namespace x4::menu_backdrop {
namespace {

// Fills the 4:3 screen with 17 sprites into ordering-table slot 10. Two tiles alternate along a row, 112 and 96 wide
// and 48 high; rows start with either in turn, so the pattern repeats every 208 columns and 96 rows.
constexpr std::uint32_t kDrawBackdrop = 0x80016124u;
constexpr std::uint32_t kDepth = 10u;
constexpr int kScreenWidth = 320;
constexpr int kRows = 5;
constexpr int kRowHeight = 48;
constexpr int kWideTile = 112;
constexpr int kNarrowTile = 96;
constexpr int kPeriod = kWideTile + kNarrowTile;
// GP0(E1h): the 4bpp page at (896, 256), and an opaque raw-texture SPRT with the backdrop's CLUT and texels.
constexpr std::uint32_t kPage = 0xE100001Eu;
constexpr std::uint32_t kSprite = 0x65000000u;
constexpr std::uint32_t kTexel = 0x784CD000u;

void drawBackdrop(Core *core) {
  psx::cpu::callOriginalResumingToReturn(*core, "menu_backdrop::drawBackdrop original", kDrawBackdrop, core->r[31]);
  const psx::present::HorizontalMargins margins = session(*core).widescreen.windows(*core).drawn;
  if (margins.total() == 0) {
    return;
  }
  std::vector<std::uint32_t> words{kPage};
  for (int row = 0; row < kRows; ++row) {
    bool wide = row % 2 == 0;
    // Two tiles left of the screen's first is the same tile.
    int x = 0;
    while (x > -margins.left) {
      x -= kPeriod;
    }
    for (; x < kScreenWidth + margins.right; wide = !wide) {
      const int width = wide ? kWideTile : kNarrowTile;
      if (x < 0 || x + width > kScreenWidth) {
        words.insert(words.end(),
                     {kSprite,
                      static_cast<std::uint32_t>(row * kRowHeight) << 16 | (static_cast<std::uint32_t>(x) & 0xFFFFu),
                      kTexel | static_cast<std::uint32_t>(wide ? 0 : kWideTile),
                      static_cast<std::uint32_t>(kRowHeight) << 16 | static_cast<std::uint32_t>(width)});
      }
      x += width;
    }
  }
  const std::uint32_t drawInfo = core->mem_r32(draw_info::kCurrentDrawInfo);
  const std::uint32_t slot = draw_info::orderingTableSlot(drawInfo, kDepth);
  const std::uint32_t next = psx::gpu::guestAddressOf(core->mem_r32(slot) & psx::gpu::kOtNextAddressMask);
  core->hostPackets.insertBefore(*core, draw_info::orderingTableRoot(drawInfo), next, words);
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kDrawBackdrop, "menu_backdrop::drawBackdrop", drawBackdrop);
}

} // namespace x4::menu_backdrop
