// counterpart.h — the other hunter's resources for player 2: its character archive and the stage's palette for
// it, read from the player's disc, lent to the resident character's member slots only while player 2 is projected.
#pragma once

#include "counterpart_sounds.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class Core;

namespace x4::coop {

// Resident archive members the counterpart lends into, each found through its scratch resource word
// (0x80035240, 0x800350A4): colours 0, effects 6/7, assembly 9, portrait 15. The body (member 2) is lent per
// decompression; members 3, 8 and 14 are byte-equal in both archives.
struct LentMember {
  std::uint32_t member;
  std::uint32_t scratchWord;
};
inline constexpr std::array<LentMember, 5> kLentMembers{{
    {0u, 0x1F800024u},
    {6u, 0x1F800034u},
    {7u, 0x1F800038u},
    {9u, 0x1F80001Cu},
    {15u, 0x1F800048u},
}};
inline constexpr std::uint32_t kBodyMember = 2u;
inline constexpr std::uint32_t kBodyScratchWord = 0x1F800014u;
// The stage palette member: 256 x 8 CLUT halfwords for rows 480-487.
inline constexpr std::uint32_t kPaletteMember = 0u;
inline constexpr std::uint32_t kPaletteType = 5u;
inline constexpr std::uint32_t kPaletteBytes = 0x1000u;
// Where the guest keeps those rows before it uploads them (0x80016000): a pass recolours a hunter there.
inline constexpr std::uint32_t kPaletteScratchWord = 0x1F800028u;
// The HUD and menu texture (member 1): 55 strips of 64 x 16 halfwords filling VRAM x 320-1023, y 176-255 column by
// column (layout type 6 of the table at 0x800F1614).
inline constexpr std::uint32_t kUiMember = 1u;
inline constexpr std::uint32_t kUiType = 0x10206u;
inline constexpr std::int32_t kUiLeft = 320;
inline constexpr std::int32_t kUiTop = 176;
inline constexpr std::int32_t kUiStripWidth = 64;
inline constexpr std::int32_t kUiStripRows = 16;
inline constexpr std::int32_t kUiStripsPerColumn = 5;
inline constexpr std::uint32_t kUiStrips = 55u;

// One halfword of the UI texture: the counterpart's and the resident character's.
struct UiPixel {
  std::uint16_t lent;
  std::uint16_t resident;
};

class Counterpart final {
public:
  // Reads both characters' archives and the stage palette `ARC/COLss_pX.ARC`; the error names what is missing.
  std::optional<std::string>
  load(Core &core, std::uint8_t resident, std::uint8_t other, std::uint8_t stage, std::uint8_t section);
  bool loaded() const {
    return loaded_;
  }

  // Exchanges the lent members and the palette rows with the resident ones in guest memory; two calls restore them. A
  // body lends its header alone, the offsets of the player's and each weapon's graphics. A
  // member larger than the resident one stands at the end of the resident body, which no player 2 pass reads, with its
  // scratch word on it.
  void exchange(Core &core);

  // Animation `index` of the graphics blob at byte `blob` of the counterpart's body, one its header names.
  struct FrameKey {
    std::uint32_t blob;
    std::uint32_t index;
  };
  // The counterpart's animation word and compressed stream for `key`; nullopt when it is out of the table.
  struct Frame {
    std::uint32_t word;
    std::vector<std::uint8_t> stream;
  };
  std::optional<Frame> frame(FrameKey key) const;

  // Player 2's palette rows as its passes left them.
  const std::vector<std::uint8_t> &palette() const {
    return palette_;
  }
  // Back to the stage's own colours.
  void resetPalette() {
    palette_ = stagePalette_;
  }
  // The rows a machine state kept.
  void setPalette(std::vector<std::uint8_t> palette) {
    if (palette.size() == palette_.size()) {
      palette_ = std::move(palette);
    }
  }
  // The UI texture halfwords at VRAM (x, y), or nullopt outside its rectangle.
  std::optional<UiPixel> uiPixel(std::int32_t x, std::int32_t y) const;

  // His sounds and voice.
  const CounterpartSounds &sounds() const {
    return sounds_;
  }

  // What was loaded, so a stage or section change loads again.
  struct Identity {
    std::uint8_t resident;
    std::uint8_t stage;
    std::uint8_t section;
    bool operator==(const Identity &) const = default;
  };
  const std::optional<Identity> &identity() const {
    return identity_;
  }

private:
  struct Lent {
    std::vector<std::uint8_t> bytes;
    std::optional<std::uint32_t> bodyOffset; // of a member too large for the resident one's place
    std::uint32_t residentWord = 0;          // its scratch word while lent
  };
  std::array<Lent, kLentMembers.size()> lent_;
  bool exchanged_ = false;
  std::vector<std::uint8_t> body_;
  std::vector<std::uint8_t> bodyHeader_; // the body's own while lent, the resident one's meanwhile
  std::vector<std::uint8_t> stagePalette_;
  std::vector<std::uint8_t> palette_;
  std::vector<std::uint8_t> ui_;
  std::vector<std::uint8_t> residentUi_;
  CounterpartSounds sounds_;
  std::optional<Identity> identity_;
  bool loaded_ = false;
};

} // namespace x4::coop
