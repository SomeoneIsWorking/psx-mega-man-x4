// SPDX-License-Identifier: AGPL-3.0-or-later
#include "saved_games.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "memcard.h"

#include <algorithm>
#include <bit>
#include <ranges>

namespace x4::save {
namespace {

constexpr std::uint32_t kFillSaveBuffer = 0x8001C07Cu; // the place at kMenuPayload from the game's state; mirrors it
constexpr std::uint32_t kWriteSave = 0x8001C4B4u;      // (menu) -> menu.result, 0 on success
constexpr std::uint32_t kCurrentData = 0x800F1D90u;    // the last save made or loaded, 0xFF at boot

// The card menu's object: +0 the save buffer, +6 the card slot, +8 the result; 0x801721BC the place's bytes.
constexpr std::uint32_t kMenu = 0x801721B0u;
constexpr std::uint32_t kMenuSlot = kMenu + 6u;
constexpr std::uint32_t kMenuResult = kMenu + 8u;
constexpr std::uint32_t kMenuPayload = 0x801721BCu;
constexpr std::uint32_t kBufferBase = 0x8015D9C8u; // holds the save buffer's address
constexpr std::uint8_t kEmptyPlace = 0xFFu;
constexpr std::size_t kBossesByte = 4;

std::uint32_t offsetOf(int place) {
  return kFirstPlace + static_cast<std::uint32_t>(place) * kPlaceBytes;
}

void sortNewestFirst(std::vector<SavedGame> &saves) {
  std::ranges::stable_sort(saves, std::ranges::greater{}, &SavedGame::writtenAt);
}

// A directory frame per block, 1 to 15; its first byte is 0xA0 to 0xA3 while the block is free. The file takes one.
bool hasFreeBlock(Memcard &card) {
  constexpr std::uint32_t kBlocks = 15;
  for (std::uint32_t block = 1; block <= kBlocks; ++block) {
    std::array<std::uint8_t, 128> entry{};
    if (card.readFrame(block, entry.data()) && (entry[0] & 0xF0u) == 0xA0u) {
      return true;
    }
  }
  return false;
}

bool holds(const std::vector<SavedGame> &saves, const PlaceBytes &bytes) {
  return std::ranges::any_of(saves, [&bytes](const SavedGame &save) {
    return save.bytes == bytes;
  });
}

} // namespace

int SavedGame::stagesCleared() const {
  return std::popcount(bytes[kBossesByte]);
}

std::optional<FileBytes> cardFile(Core &core) {
  Memcard &card = core.game->memcard;
  const int block = card.dirFind(kFileName);
  FileBytes bytes(kFileBytes);
  if (block < 0 || !card.readFile(block, 0, bytes)) {
    return std::nullopt;
  }
  return bytes;
}

FileBytes emptyFile() {
  FileBytes file(kFileBytes);
  for (int place = 0; place < kPlaces; ++place) {
    file[offsetOf(place)] = kEmptyPlace;
  }
  return file;
}

PlaceBytes placeOf(const FileBytes &file, int place) {
  PlaceBytes bytes{};
  std::copy_n(file.begin() + offsetOf(place), kPlaceBytes, bytes.begin());
  return bytes;
}

bool emptyPlace(const PlaceBytes &bytes) {
  return bytes[0] == kEmptyPlace;
}

std::vector<SavedGame> cardSaves(Core &core) {
  std::vector<SavedGame> saves;
  const std::optional<FileBytes> file = cardFile(core);
  if (!file) {
    return saves;
  }
  // The card stamps the file, not its places; a place written lately is among the kept copies with its own time.
  const std::vector<psx::platform::CardAutosave::KeptSave> kept = core.game->cardAutosave.keptSaves();
  for (int place = 0; place < kPlaces; ++place) {
    const PlaceBytes bytes = placeOf(*file, place);
    if (emptyPlace(bytes)) {
      continue;
    }
    SavedGame save{.kind = SavedGame::Kind::Place, .place = place, .bytes = bytes};
    for (const auto &copy : kept) {
      if (!copy.automatic && copy.bytes.size() >= kFileBytes && placeOf(copy.bytes, 0) == bytes) {
        save.writtenAt = copy.writtenAt;
        break;
      }
    }
    saves.push_back(save);
  }
  sortNewestFirst(saves);
  return saves;
}

std::vector<SavedGame> allSaves(Core &core) {
  std::vector<SavedGame> saves = cardSaves(core);
  for (const auto &copy : core.game->cardAutosave.keptSaves()) {
    if (copy.bytes.size() < kFileBytes) {
      continue;
    }
    const PlaceBytes bytes = placeOf(copy.bytes, 0);
    // A kept copy of a save the player made is listed once, as that save, while the card still has it.
    if (!emptyPlace(bytes) && (copy.automatic || !holds(saves, bytes))) {
      saves.push_back({.kind = copy.automatic ? SavedGame::Kind::Autosave : SavedGame::Kind::Place,
                       .bytes = bytes,
                       .writtenAt = copy.writtenAt});
    }
  }
  sortNewestFirst(saves);
  PlaceBytes memory{};
  for (std::uint32_t i = 0; i < kPlaceBytes; ++i) {
    memory[i] = core.mem_r8(kCurrentData + i);
  }
  if (!emptyPlace(memory) && !holds(saves, memory)) {
    saves.insert(saves.begin(), {.kind = SavedGame::Kind::Unsaved, .bytes = memory});
  }
  return saves;
}

std::optional<int> freePlace(Core &core) {
  const std::optional<FileBytes> file = cardFile(core);
  if (!file) {
    return hasFreeBlock(core.game->memcard) ? std::optional<int>(0) : std::nullopt;
  }
  for (int place = 0; place < kPlaces; ++place) {
    if (emptyPlace(placeOf(*file, place))) {
      return place;
    }
  }
  return std::nullopt;
}

bool writePlace(Core &core, const FileBytes &file, int place) {
  const std::uint32_t buffer = core.mem_r32(kBufferBase);
  for (std::uint32_t i = 0; i < kFileBytes; ++i) {
    core.mem_w8(buffer + i, file[i]);
  }
  core.mem_w32(kMenu, buffer);
  core.mem_w32(kMenuPayload, buffer + offsetOf(place));
  core.mem_w8(kMenuSlot, 0);
  core.mem_w8(kMenuResult, 0);
  psx::cpu::callGuestNow(core, "saved_games::writePlace", kFillSaveBuffer);
  psx::cpu::callGuestNow(core, "saved_games::writePlace", kWriteSave, kMenu);
  return core.mem_r8(kMenuResult) == 0u;
}

void holdInMemory(Core &core, std::span<const std::uint8_t> bytes) {
  for (std::uint32_t i = 0; i < kPlaceBytes; ++i) {
    core.mem_w8(kCurrentData + i, bytes[i]);
  }
}

} // namespace x4::save
