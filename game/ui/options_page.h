// options_page.h - the options page behind the pause menu's OPTION entry (plan 0074): the title's own settings, and
// the retail button configuration as one of its rows.
#pragma once

#include <cstddef>
#include <cstdint>

class Core;

namespace x4::options_page {

class OptionsPage {
public:
  // One frame of the page, in place of the button configuration the entry opened; `bar` is the pause menu's object.
  // True when the retail configuration is to run this frame instead.
  bool frame(Core &core, std::uint32_t bar);

private:
  enum class Leaving : std::uint8_t { No, ToButtons, ToMenu };

  void input(Core &core);
  void draw(Core &core) const;

  std::size_t row_ = 0;
  bool shown_ = false;
  Leaving leaving_ = Leaving::No;
};

void registerOverrides(Core &core);

} // namespace x4::options_page
