// text_fonts.h - the game's text fonts as psxport draws them from outline fonts (plan 0076).
//
// Every menu, caption and dialogue draws its letters as raw 16x16 sprites (GP0 7Dh) from the 4bpp page at (960, 256),
// resident from boot, in the CLUTs 0x7800 to 0x7805: a tall slanted font from v 0 with the pad buttons, the
// dialogue font with small letters from v 64 and the condensed menu font from v 144. The bitmaps are light letters
// (indices 0xC to 0xE) with a dark, blended edge (2 to 9), so each is lettered in Fira Sans, leaned, over its ink with
// a thin rim. The corner brackets and the two Japanese stops keep their bitmaps, as does a button in a PlayStation
// player's hand.
#pragma once

#include "host_input.h"
#include "outline_text.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

class Core;

namespace x4::text_fonts {

using psx::present::OutlineFace;
using psx::present::OutlineGlyph;

inline constexpr psx::gpu::TexPage kPage{.x = 960, .y = 256, .depth = psx::gpu::TexDepth::Indexed4};
inline constexpr psx::present::OutlineGrid kGrid{.cellWidth = 16, .cellHeight = 16, .columns = 16};

inline constexpr psx::present::OutlineLettering kLettering{
    .fillFirst = 0xC, .fillCount = 3, .rimIndex = 3, .rimWidth = 0.5, .lean = 0.25};
// Dots and dashes, too thin to spare a rim.
inline constexpr psx::present::OutlineLettering kThin{.fillFirst = 0xE, .fillCount = 1, .rimIndex = 3, .lean = 0.25};
// The CLUT index a button takes outside PlayStation pads.
inline constexpr int kButtonInk = 0xA;

constexpr OutlineGlyph letter(int u, int v, int width, int height, std::u32string_view text) {
  return {.u = static_cast<std::uint16_t>(u),
          .v = static_cast<std::uint16_t>(v),
          .width = static_cast<std::uint16_t>(width),
          .height = static_cast<std::uint16_t>(height),
          .text = text};
}

inline constexpr std::array<OutlineGlyph, 53> kTallGlyphs{{
    letter(4, 3, 9, 12, U"0"),
    letter(21, 3, 5, 12, U"1"),
    letter(35, 3, 9, 11, U"2"),
    letter(51, 3, 9, 12, U"3"),
    letter(66, 3, 9, 12, U"4"),
    letter(83, 3, 9, 12, U"5"),
    letter(99, 3, 9, 12, U"6"),
    letter(116, 3, 9, 12, U"7"),
    letter(131, 3, 9, 12, U"8"),
    letter(147, 3, 9, 12, U"9"),
    letter(162, 3, 11, 12, U"A"),
    letter(179, 3, 11, 11, U"B"),
    letter(195, 3, 11, 12, U"C"),
    letter(211, 3, 11, 11, U"D"),
    letter(227, 3, 11, 11, U"E"),
    letter(243, 3, 12, 12, U"F"),
    letter(3, 19, 11, 12, U"G"),
    letter(19, 19, 12, 12, U"H"),
    letter(38, 19, 5, 12, U"I"),
    letter(52, 19, 9, 12, U"J"),
    letter(67, 19, 11, 12, U"K"),
    letter(84, 19, 9, 11, U"L"),
    letter(97, 19, 14, 12, U"M"),
    letter(115, 19, 12, 12, U"N"),
    letter(131, 19, 11, 12, U"O"),
    letter(147, 19, 11, 12, U"P"),
    letter(163, 19, 11, 12, U"Q"),
    letter(179, 19, 11, 12, U"R"),
    letter(195, 19, 11, 12, U"S"),
    letter(212, 19, 11, 12, U"T"),
    letter(227, 19, 12, 12, U"U"),
    letter(244, 19, 11, 12, U"V"),
    letter(2, 35, 13, 12, U"W"),
    letter(18, 35, 12, 12, U"X"),
    letter(36, 35, 11, 12, U"Y"),
    letter(51, 35, 11, 11, U"Z"),
    letter(195, 35, 11, 11, U"+"),
    {.u = 211, .v = 40, .width = 11, .height = 1, .text = U"-", .lettering = &kThin},
    {.u = 34, .v = 60, .width = 2, .height = 2, .text = U".", .lettering = &kThin},
    letter(50, 60, 3, 4, U","),
    {.u = 66, .v = 55, .width = 13, .height = 3, .text = U"…", .lettering = &kThin},
    letter(86, 55, 5, 4, U"·"),
    letter(102, 51, 5, 11, U"!"),
    letter(117, 51, 8, 11, U"?"),
    {.u = 132, .v = 56, .width = 9, .height = 5, .face = OutlineFace::Symbol, .text = U"▼"},
    kGrid.button(2 * 16 + 4, psx::input::kButtonL1, true),
    kGrid.button(2 * 16 + 5, psx::input::kButtonL2, true),
    kGrid.button(2 * 16 + 6, psx::input::kButtonR1, true),
    kGrid.button(2 * 16 + 7, psx::input::kButtonR2, true),
    kGrid.button(2 * 16 + 8, psx::input::kButtonCircle, true),
    kGrid.button(2 * 16 + 9, psx::input::kButtonCross, true),
    kGrid.button(2 * 16 + 10, psx::input::kButtonTriangle, true),
    kGrid.button(2 * 16 + 11, psx::input::kButtonSquare, true),
}};
inline constexpr std::array<OutlineGlyph, 78> kTextGlyphs{{
    letter(2, 66, 8, 12, U"0"),
    letter(19, 67, 5, 10, U"1"),
    letter(33, 66, 9, 11, U"2"),
    letter(50, 66, 8, 12, U"3"),
    letter(65, 67, 9, 10, U"4"),
    letter(81, 67, 9, 11, U"5"),
    letter(97, 66, 8, 12, U"6"),
    letter(113, 67, 9, 10, U"7"),
    letter(129, 66, 9, 12, U"8"),
    letter(146, 66, 8, 12, U"9"),
    letter(161, 67, 10, 10, U"A"),
    letter(176, 67, 10, 10, U"B"),
    letter(193, 67, 10, 10, U"C"),
    letter(208, 67, 10, 10, U"D"),
    letter(226, 67, 9, 10, U"E"),
    letter(242, 67, 9, 10, U"F"),
    letter(1, 83, 10, 10, U"G"),
    letter(17, 83, 10, 10, U"H"),
    letter(36, 83, 5, 10, U"I"),
    letter(49, 83, 9, 10, U"J"),
    letter(65, 83, 11, 10, U"K"),
    letter(81, 83, 8, 10, U"L"),
    letter(96, 83, 11, 10, U"M"),
    letter(112, 83, 10, 10, U"N"),
    letter(129, 83, 10, 10, U"O"),
    letter(146, 83, 9, 10, U"P"),
    letter(161, 83, 10, 11, U"Q"),
    letter(176, 83, 10, 10, U"R"),
    letter(193, 83, 9, 10, U"S"),
    letter(209, 83, 9, 10, U"T"),
    letter(225, 83, 10, 10, U"U"),
    letter(241, 83, 9, 10, U"V"),
    letter(0, 99, 12, 10, U"W"),
    letter(16, 99, 11, 10, U"X"),
    letter(33, 99, 9, 10, U"Y"),
    letter(49, 99, 10, 10, U"Z"),
    letter(65, 101, 8, 8, U"a"),
    letter(82, 99, 8, 10, U"b"),
    letter(98, 101, 8, 8, U"c"),
    letter(113, 99, 9, 10, U"d"),
    letter(130, 101, 8, 8, U"e"),
    letter(147, 99, 5, 10, U"f"),
    letter(161, 101, 9, 11, U"g"),
    letter(178, 99, 8, 10, U"h"),
    letter(195, 99, 4, 10, U"i"),
    letter(211, 99, 6, 13, U"j"),
    letter(226, 99, 8, 10, U"k"),
    letter(244, 99, 4, 10, U"l"),
    letter(0, 117, 11, 8, U"m"),
    letter(18, 117, 8, 8, U"n"),
    letter(34, 117, 8, 8, U"o"),
    letter(49, 117, 9, 11, U"p"),
    letter(66, 117, 8, 11, U"q"),
    letter(83, 117, 6, 8, U"r"),
    letter(98, 117, 7, 8, U"s"),
    letter(115, 116, 5, 9, U"t"),
    letter(130, 117, 8, 8, U"u"),
    letter(146, 117, 8, 8, U"v"),
    letter(160, 117, 11, 8, U"w"),
    letter(177, 117, 9, 8, U"x"),
    letter(194, 117, 8, 11, U"y"),
    letter(210, 117, 8, 8, U"z"),
    letter(225, 115, 8, 10, U"/"),
    {.u = 243, .v = 115, .width = 7, .height = 11, .face = OutlineFace::Prompt, .text = U"↓"},
    {.u = 3, .v = 131, .width = 7, .height = 11, .face = OutlineFace::Prompt, .text = U"↑"},
    {.u = 16, .v = 134, .width = 11, .height = 6, .face = OutlineFace::Prompt, .text = U"←"},
    {.u = 32, .v = 134, .width = 11, .height = 6, .face = OutlineFace::Prompt, .text = U"→"},
    letter(50, 132, 8, 8, U"+"),
    {.u = 66, .v = 135, .width = 7, .height = 2, .text = U"-", .lettering = &kThin},
    letter(82, 139, 3, 4, U","),
    {.u = 98, .v = 139, .width = 2, .height = 2, .text = U".", .lettering = &kThin},
    letter(116, 131, 4, 10, U"!"),
    letter(130, 131, 7, 10, U"?"),
    letter(148, 129, 6, 4, U"“"),
    letter(162, 129, 6, 4, U"”"),
    letter(179, 129, 3, 4, U"’"),
    {.u = 196, .v = 136, .width = 2, .height = 2, .text = U"·", .lettering = &kThin},
    {.u = 208, .v = 135, .width = 11, .height = 3, .text = U"…", .lettering = &kThin},
}};
inline constexpr std::array<OutlineGlyph, 43> kMenuGlyphs{{
    letter(1, 146, 6, 12, U"0"),
    letter(18, 147, 4, 10, U"1"),
    letter(33, 146, 6, 11, U"2"),
    letter(49, 146, 6, 12, U"3"),
    letter(65, 147, 6, 11, U"4"),
    letter(80, 147, 7, 11, U"5"),
    letter(97, 146, 6, 12, U"6"),
    letter(112, 147, 8, 10, U"7"),
    letter(129, 146, 6, 12, U"8"),
    letter(145, 146, 6, 12, U"9"),
    letter(160, 147, 7, 10, U"A"),
    letter(176, 147, 7, 10, U"B"),
    letter(192, 147, 7, 10, U"C"),
    letter(208, 147, 7, 10, U"D"),
    letter(224, 147, 7, 10, U"E"),
    letter(241, 147, 6, 10, U"F"),
    letter(1, 163, 7, 10, U"G"),
    letter(16, 163, 7, 10, U"H"),
    letter(34, 163, 4, 10, U"I"),
    letter(49, 163, 6, 10, U"J"),
    letter(64, 163, 8, 10, U"K"),
    letter(81, 163, 6, 10, U"L"),
    letter(96, 163, 7, 10, U"M"),
    letter(112, 163, 7, 10, U"N"),
    letter(128, 163, 7, 10, U"O"),
    letter(145, 163, 6, 10, U"P"),
    letter(160, 163, 7, 11, U"Q"),
    letter(176, 163, 7, 10, U"R"),
    letter(192, 163, 7, 10, U"S"),
    letter(209, 163, 6, 10, U"T"),
    letter(224, 163, 8, 10, U"U"),
    letter(241, 163, 6, 10, U"V"),
    letter(0, 179, 7, 10, U"W"),
    letter(16, 179, 8, 10, U"X"),
    letter(33, 179, 7, 10, U"Y"),
    letter(48, 179, 7, 10, U"Z"),
    {.u = 65, .v = 183, .width = 6, .height = 2, .text = U"-", .lettering = &kThin},
    letter(89, 187, 3, 4, U","),
    {.u = 98, .v = 187, .width = 2, .height = 2, .text = U".", .lettering = &kThin},
    letter(113, 179, 5, 10, U"!"),
    letter(129, 179, 6, 10, U"?"),
    {.u = 144, .v = 184, .width = 8, .height = 2, .text = U"…", .lettering = &kThin},
    {.u = 170, .v = 187, .width = 2, .height = 2, .text = U".", .lettering = &kThin},
}};

constexpr psx::present::OutlineFont font(std::span<const OutlineGlyph> glyphs, const char *face) {
  return {.page = kPage,
          .glyphs = glyphs,
          .textFace = face,
          .symbolFace = "NotoSansJP-Symbols.ttf",
          .buttonInk = kButtonInk,
          .lettering = kLettering};
}

enum Font : std::uint8_t { kTall, kText, kMenu };
inline constexpr std::array<psx::present::OutlineFont, 3> kFonts{font(kTallGlyphs, "FiraSans-Regular.ttf"),
                                                                 font(kTextGlyphs, "FiraSans-Bold.ttf"),
                                                                 font(kMenuGlyphs, "FiraSansCondensed-Bold.ttf")};
inline constexpr std::uint8_t kTextRow = 64;
inline constexpr std::uint8_t kMenuRow = 144;
inline constexpr std::uint8_t kEndRow = 192;

// Names a packet by its own words: no other sprite of the game takes these CLUTs.
class Glyphs final : public psx::present::OutlineGlyphs {
public:
  explicit Glyphs(Core &core) : core_(core) {}
  [[nodiscard]] std::optional<std::uint8_t> glyphFont(std::uint32_t packet) const override;

private:
  Core &core_;
};

} // namespace x4::text_fonts
