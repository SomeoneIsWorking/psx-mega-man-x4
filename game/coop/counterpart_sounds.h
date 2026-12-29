// counterpart_sounds.h — player 2's own sounds and voice. A character's archive holds two sound banks (libsnd VABs):
// his weapon and movement sounds, and his voice. Sound RAM has room for player 1's alone, so the counterpart's samples
// stand in the SPU's second sound RAM, and their heads are lent to the game's sound calls while player 2 is projected.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

class Core;

namespace x4::coop {

// (bank, sound, object) starts a sound; (bank, sound) ends one. A bank's sound names its first voice and how many.
inline constexpr std::uint32_t kPlaySound = 0x8001540Cu;
inline constexpr std::uint32_t kStopSound = 0x80015930u;

// An archive's members with a bank's head and its samples.
struct SoundMembers {
  std::uint32_t bank;
  std::uint32_t head;
  std::uint32_t samples;
};
inline constexpr std::array<SoundMembers, 2> kSoundMembers{{{1u, 10u, 11u}, {3u, 12u, 13u}}};

class CounterpartSounds final {
public:
  // One bank of the archive; the error says what is wrong with it.
  std::optional<std::string>
  load(std::uint32_t bank, std::span<const std::uint8_t> head, std::span<const std::uint8_t> samples);
  // Copies the loaded samples to the SPU's second sound RAM.
  void uploadSamples() const;

  // The game's sound call in the registers, made with the counterpart's banks when `playerTwo`.
  void call(Core &core, std::uint32_t entry, bool playerTwo) const;

private:
  struct Bank {
    std::vector<std::uint8_t> head; // as the game's library leaves it in guest RAM: sample addresses filled in
    std::uint32_t vab = 0;          // offset of the VAB head, after the bank's list of sounds
    std::vector<std::uint8_t> samples;
  };
  const Bank *bank(std::uint32_t number) const;

  std::array<Bank, kSoundMembers.size()> banks_;
};

} // namespace x4::coop
