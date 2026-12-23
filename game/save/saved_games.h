// SPDX-License-Identifier: AGPL-3.0-or-later
// saved_games.h - the player's saved games: the card file's places and the autosave copies, as one list, and the one
// way to write a place or load a save, through the game's own routines.
//
// The card file "BASLUS-00561" (0x2000 bytes) holds three places of 0x2A bytes at +0x200: +0 the hunter (0 X, 1 Zero,
// 0xFF an empty place), +4 a bit for each beaten boss.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

class Core;

namespace x4::save {

// The file name the retail save routine opens and the bytes it writes (0x8001C8F4).
inline constexpr const char *kFileName = "BASLUS-00561";
inline constexpr std::uint32_t kFileBytes = 0x2000;
inline constexpr std::uint32_t kFirstPlace = 0x200u;
inline constexpr std::uint32_t kPlaceBytes = 0x2Au;
inline constexpr int kPlaces = 3;

using FileBytes = std::vector<std::uint8_t>;
using PlaceBytes = std::array<std::uint8_t, kPlaceBytes>;

struct SavedGame {
  enum class Kind : std::uint8_t {
    Place,    // on the card, in `place`
    Autosave, // a host copy
    Unsaved,  // the game in memory, held nowhere else
  };
  Kind kind = Kind::Place;
  int place = 0;
  PlaceBytes bytes{};
  std::uint64_t writtenAt = 0; // Unix seconds; 0 unknown

  [[nodiscard]] bool zero() const {
    return (bytes[0] & 1u) != 0;
  }
  [[nodiscard]] int stagesCleared() const;
};

// The card's save file; none when the card has no such file.
[[nodiscard]] std::optional<FileBytes> cardFile(Core &core);
// A save file with every place empty, as the card menu leaves a new one (0x80019D04).
[[nodiscard]] FileBytes emptyFile();
[[nodiscard]] PlaceBytes placeOf(const FileBytes &file, int place);
[[nodiscard]] bool emptyPlace(const PlaceBytes &bytes);

// The saves on the card, newest first; one whose time is not known comes after the others.
[[nodiscard]] std::vector<SavedGame> cardSaves(Core &core);
// Those, the autosaves and the game in memory when no save holds it.
[[nodiscard]] std::vector<SavedGame> allSaves(Core &core);
// The first empty place; none when all three are taken, or when the card has no block for a new file.
[[nodiscard]] std::optional<int> freePlace(Core &core);

// The game in memory written to `place` of `file` and the file to the card by the retail routines (0x8001C07C,
// 0x8001C4B4). False when the card refused it; the retail routine has then put its own message on the screen.
[[nodiscard]] bool writePlace(Core &core, const FileBytes &file, int place);
// `bytes` become the game in memory, which the title's "current data" step (0x8001EE08) loads and starts.
void holdInMemory(Core &core, std::span<const std::uint8_t> bytes);

} // namespace x4::save
