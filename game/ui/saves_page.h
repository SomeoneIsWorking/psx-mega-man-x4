// saves_page.h - the list of saves in place of the card menu's screens (plan 0078): loading from the title menu, and
// saving where the game's own menus offer it.
#pragma once

#include "saved_games.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

class Core;

namespace x4::saves_page {

class SavesPage {
public:
  // One frame of loading, `title` the title object in the card menu's state.
  void loadFrame(Core &core, std::uint32_t title);
  // One frame of saving, `engine` the engine object in the card menu's state.
  void saveFrame(Core &core, std::uint32_t engine);
  // The list stands over the game's card menu, which knows nothing of it.
  [[nodiscard]] bool isOpen() const {
    return step_ != Step::Closed;
  }

private:
  enum class Step : std::uint8_t { Closed, List, Replace, Told, Loading, Leaving };

  void open(Core &core, std::vector<save::SavedGame> saves);
  void tell(std::string_view words);
  // The row a press moved to, or none pressed.
  void moveRow(Core &core, std::uint16_t pressed, std::size_t rows);
  void writeTo(Core &core, int place);
  void saveInput(Core &core, std::uint32_t engine);
  void draw(Core &core, std::string_view heading) const;

  Step step_ = Step::Closed;
  std::vector<save::SavedGame> saves_;
  std::optional<int> free_; // the place a new save takes, the list's first row
  std::size_t row_ = 0;
  bool replace_ = false; // the answer to the question, No first
  std::string_view words_;
  bool failed_ = false;
};

void registerOverrides(Core &core);

} // namespace x4::saves_page
