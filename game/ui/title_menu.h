// title_menu.h - the title menu's LOAD GAME row, shown when there is a save (plan 0078). The three retail rows and
// their steps stay the guest's.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

class Core;

namespace x4::title_menu {

class TitleMenu {
public:
  // The menu was set up; `hasSaves` shows the row.
  void opened(bool hasSaves) {
    row_ = hasSaves;
  }
  [[nodiscard]] bool hasRow() const {
    return row_;
  }

  // A row that leads to another screen was taken: remembers how the picture's background layers stand. Those screens
  // hide the layers, and the guest puts back only some of what it changed.
  void keepPicture(Core &core);
  // The menu is set up again; no effect unless a picture was kept.
  void restorePicture(Core &core);
  // A game starts instead.
  void forgetPicture() {
    picture_.reset();
  }

private:
  static constexpr std::uint32_t kLayers = 0x801419B0u;
  static constexpr std::uint32_t kLayerBytes = 0x54u;
  static constexpr std::uint32_t kLayerCount = 3u;

  bool row_ = false;
  std::optional<std::array<std::uint8_t, kLayerBytes * kLayerCount>> picture_;
};

void registerOverrides(Core &core);

} // namespace x4::title_menu
