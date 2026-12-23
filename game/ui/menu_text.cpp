#include "menu_text.h"

#include "core.h"
#include "draw_info.h"
#include "game.h"
#include "ordering_table.h"

#include <array>

namespace x4::menu_text {
namespace {

constexpr std::uint32_t kFrameIndex = 0x1F800000u;
constexpr std::uint32_t kArena = 0x8015D9D0u;
constexpr std::uint32_t kArenaStride = 0x4000u;
constexpr std::uint32_t kPacketBytes = 16u;
constexpr std::uint32_t kLayerPackets = 1008u; // three layers of 21 by 16 tiles
constexpr std::uint32_t kDepth = 4u;
constexpr std::uint32_t kMenuRow = 144u;
constexpr std::uint32_t kWhite = 0x7800u;
constexpr std::uint32_t kBlue = 0x7802u;
constexpr std::uint32_t kOrange = 0x7803u;
constexpr std::uint32_t kTitleLit = 0x7806u;
constexpr std::uint32_t kTitleDim = 0x7807u;

// Cells of both fonts: 0-9 and A-Z from the first, the menu font's marks after them.
int cellOf(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'z') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'Z') {
    return c - 'A' + 10;
  }
  switch (c) {
  case '-':
    return 36;
  case ',':
    return 37;
  case '.':
    return 38;
  case '!':
    return 39;
  case '?':
    return 40;
  default:
    return -1;
  }
}

} // namespace

Text::Text(Core &core, Room room)
    : core_(core), drawInfo_(core.mem_r32(draw_info::kCurrentDrawInfo)),
      slot_(draw_info::orderingTableSlot(drawInfo_, kDepth)),
      next_(kArena + core.mem_r32(kFrameIndex) * kArenaStride +
            (room == Room::PastLayers ? kLayerPackets * kPacketBytes : 0u)) {}

void Text::menu(int x, int y, std::string_view text, bool selected) {
  write({.x = x, .y = y}, text, {.firstRow = kMenuRow, .advance = kMenuAdvance, .clut = selected ? kOrange : kWhite});
}

void Text::titleRow(int x, int y, std::string_view text, bool selected) {
  write({.x = x, .y = y},
        text,
        {.firstRow = kMenuRow, .advance = kMenuAdvance, .clut = selected ? kTitleLit : kTitleDim});
}

void Text::heading(int y, std::string_view text) {
  const int x = (kScreenWidth - static_cast<int>(text.size()) * kHeadingAdvance) / 2;
  write({.x = x, .y = y}, text, {.firstRow = 0, .advance = kHeadingAdvance, .clut = kBlue});
}

void Text::centred(int y, std::string_view text, bool selected) {
  menu((kScreenWidth - static_cast<int>(text.size()) * kMenuAdvance) / 2, y, text, selected);
}

void Text::button(int x, int y, Button button) {
  sprite({.x = x, .y = y}, static_cast<std::uint32_t>(button), {.firstRow = 0, .advance = 0, .clut = kWhite});
}

void Text::finish() {
  if (last_ != 0) {
    constexpr std::array<std::uint32_t, 1> kPage{0xE100001Fu}; // 4bpp at (960, 256)
    core_.hostPackets.insertBefore(core_, draw_info::orderingTableRoot(drawInfo_), last_, kPage);
  }
}

void Text::write(Point at, std::string_view text, const Style &style) {
  for (const char c : text) {
    if (const int cell = cellOf(c); cell >= 0) {
      sprite(at, static_cast<std::uint32_t>(cell), style);
    }
    at.x += style.advance;
  }
}

void Text::sprite(Point at, std::uint32_t cell, const Style &style) {
  constexpr std::uint32_t kLink = psx::gpu::kOtNextAddressMask;
  core_.mem_w32(next_, (core_.mem_r32(next_) & ~kLink) | (core_.mem_r32(slot_) & kLink));
  core_.mem_w32(slot_, (core_.mem_r32(slot_) & ~kLink) | (next_ & kLink));
  core_.mem_w8(next_ + 7u, 0x7Du); // opaque: a tile drawn from this packet may have been semi-transparent
  core_.mem_w16(next_ + 8u, static_cast<std::uint16_t>(at.x));
  core_.mem_w16(next_ + 10u, static_cast<std::uint16_t>(at.y));
  core_.mem_w32(next_ + 12u, style.clut << 16 | (style.firstRow + (cell / 16u) * 16u) << 8 | (cell % 16u) * 16u);
  last_ = next_;
  next_ += kPacketBytes;
}

} // namespace x4::menu_text
