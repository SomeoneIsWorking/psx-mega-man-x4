// menu_text.h - lines of text the port writes on the menu screens, in the game's own fonts.
#pragma once

#include <cstdint>
#include <string_view>

class Core;

namespace x4::menu_text {

// The pad buttons of the tall font's page.
enum class Button : std::uint8_t { Circle = 40, Cross = 41, Triangle = 42, Square = 43 };

// The text sprites of one frame: the tile layers' arena (0x400 SPRT_16 packets a frame, their lengths laid out at
// boot), linked into the ordering table in front of the backdrop.
class Text {
public:
  static constexpr int kMenuAdvance = 8;
  static constexpr int kHeadingAdvance = 12;
  static constexpr int kScreenWidth = 320;

  // The packets a screen leaves: all of them where no tile layer is drawn, the last sixteen where the layers are.
  enum class Room : std::uint8_t { Arena, PastLayers };

  explicit Text(Core &core, Room room = Room::Arena);

  // `text` in the condensed menu font, eight columns a letter.
  void menu(int x, int y, std::string_view text, bool selected);
  // `text` in the menu font with the palettes of the title menu's rows.
  void titleRow(int x, int y, std::string_view text, bool selected);
  // `text` in the tall font of the menu headings, across the middle of the screen.
  void heading(int y, std::string_view text);
  // `text` in the menu font across the middle of the screen.
  void centred(int y, std::string_view text, bool selected = false);
  void button(int x, int y, Button button);
  // The letters' texture page, in front of the first drawn. Last.
  void finish();

private:
  struct Point {
    int x;
    int y;
  };
  struct Style {
    std::uint32_t firstRow;
    int advance;
    std::uint32_t clut;
  };

  void write(Point at, std::string_view text, const Style &style);
  void sprite(Point at, std::uint32_t cell, const Style &style);

  Core &core_;
  std::uint32_t drawInfo_;
  std::uint32_t slot_;
  std::uint32_t next_;
  // The packet linked last, which the walk draws first.
  std::uint32_t last_ = 0;
};

} // namespace x4::menu_text
