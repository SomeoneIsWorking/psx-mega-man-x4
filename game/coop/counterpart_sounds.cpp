#include "counterpart_sounds.h"

#include "core.h"
#include "counterpart.h"
#include "executable_write_source.h"
#include "resumable_guest_call.h"
#include "spu_beetle.h"

#include <cstddef>
#include <cstring>
#include <lucent/log.h>

namespace x4::coop {
namespace {

// A bank's member: a word whose low 24 bits are the VAB head's offset, the samples' size, then four bytes a sound.
constexpr std::uint32_t kOffsetMask = 0xFFFFFFu;
constexpr std::uint32_t kSounds = 8u;
// A sound: byte 0 its kind in the top two bits (1 a sequence), byte 3 its first voice and, from bit 5, one less than
// its voices.
constexpr std::uint32_t kSoundBytes = 4u;
constexpr std::uint32_t kKindShift = 6u;
constexpr std::uint32_t kSequence = 1u;
constexpr std::uint32_t kVoiceByte = 3u;
constexpr std::uint32_t kFirstVoiceMask = 0x1Fu;
constexpr std::uint32_t kMoreVoicesShift = 5u;
constexpr std::uint32_t kMoreVoicesMask = 3u;
constexpr std::uint32_t kVoices = 24u;

// The VAB head (libsnd, version 5 and later): 128 programs of 16 bytes at 0x20, 16 tones of 32 bytes for each program
// used, then 256 sample sizes in units of 8 bytes. Opening it writes each program's place among the used ones at +8 and
// the samples' addresses, two a program, at +0xC.
constexpr std::uint32_t kVabMagic = 0x56414270u; // "pBAV"
constexpr std::uint32_t kProgramsUsed = 0x12u;
constexpr std::uint32_t kSampleCount = 0x16u;
constexpr std::uint32_t kPrograms = 0x20u;
constexpr std::uint32_t kProgramCount = 128u;
constexpr std::uint32_t kProgramBytes = 16u;
constexpr std::uint32_t kProgramPlace = 8u;
constexpr std::uint32_t kProgramSamples = 0xCu;
constexpr std::uint32_t kTones = kPrograms + kProgramCount * kProgramBytes;
constexpr std::uint32_t kTonesBytes = 16u * 32u;
constexpr std::uint32_t kSizeCount = 256u;
constexpr std::uint32_t kAddressShift = 3u;

// Where the banks stand in the second sound RAM; the first 4 KB of sound RAM are the SPU's own.
constexpr std::array<std::uint32_t, kSoundMembers.size()> kSampleBases{0x1000u, 0x40000u};
constexpr std::uint32_t kSoundRamBytes = 0x80000u;

// The game's tables by bank: the library's id of its VAB, its list of sounds and the list's end.
constexpr std::uint32_t kVabIds = 0x8013E198u;
constexpr std::uint32_t kSoundLists = 0x80141F50u;
constexpr std::uint32_t kSoundListEnds = 0x80141EE8u;
// The library's tables by id: a VAB's head, programs and tones.
constexpr std::uint32_t kVabHeads = 0x80141840u;
constexpr std::uint32_t kVabPrograms = 0x801406B8u;
constexpr std::uint32_t kVabTones = 0x80141888u;
constexpr std::uint32_t kVabIdCount = 16u;
// The start address each voice gets at the library's next tick, 16 bytes a voice.
constexpr std::uint32_t kStartAddresses = 0x80166D96u;
constexpr std::uint32_t kVoiceStride = 16u;
// No sample starts here: the last 8 bytes of sound RAM.
constexpr std::uint16_t kNotStarted = 0xFFFFu;

std::uint32_t halfword(std::span<const std::uint8_t> bytes, std::size_t offset) {
  return static_cast<std::uint32_t>(bytes[offset] | (bytes[offset + 1u] << 8));
}

std::uint32_t word(std::span<const std::uint8_t> bytes, std::size_t offset) {
  return halfword(bytes, offset) | (halfword(bytes, offset + 2u) << 16);
}

void storeHalfword(std::span<std::uint8_t> bytes, std::size_t offset, std::uint32_t value) {
  bytes[offset] = static_cast<std::uint8_t>(value);
  bytes[offset + 1u] = static_cast<std::uint8_t>(value >> 8);
}

// Guest bytes replaced until the end of the scope.
class LentBytes final {
public:
  LentBytes(Core &core, std::uint32_t address, std::span<const std::uint8_t> bytes)
      : core_(core), address_(address), kept_(bytes.size()) {
    core_.readBytes(address_, kept_);
    core_.mem_write(address_, bytes, psx::cpu::ExecutableWriteSource::Native);
  }
  ~LentBytes() {
    core_.mem_write(address_,
                    std::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t *>(kept_.data()), kept_.size()),
                    psx::cpu::ExecutableWriteSource::Native);
  }
  LentBytes(const LentBytes &) = delete;
  LentBytes &operator=(const LentBytes &) = delete;

private:
  Core &core_;
  std::uint32_t address_;
  std::vector<std::byte> kept_;
};

class LentWord final {
public:
  LentWord(Core &core, std::uint32_t address, std::uint32_t value)
      : core_(core), address_(address), kept_(core.mem_r32(address)) {
    core_.mem_w32(address_, value);
  }
  ~LentWord() {
    core_.mem_w32(address_, kept_);
  }
  LentWord(const LentWord &) = delete;
  LentWord &operator=(const LentWord &) = delete;

private:
  Core &core_;
  std::uint32_t address_;
  std::uint32_t kept_;
};

// The voices of the sound the registers name, a bit each; none for a sequence, which plays from player 1's banks.
std::uint32_t voicesOf(Core &core, std::uint32_t bank, std::uint32_t sound) {
  const std::uint32_t list = core.mem_r32(kSoundLists + bank * 4u);
  const std::uint32_t at = list + sound * kSoundBytes;
  if (list == 0u || at >= core.mem_r32(kSoundListEnds + bank * 4u) || core.mem_r8(at) >> kKindShift == kSequence) {
    return 0u;
  }
  const std::uint32_t voices = core.mem_r8(at + kVoiceByte);
  const std::uint32_t count = ((voices >> kMoreVoicesShift) & kMoreVoicesMask) + 1u;
  return ((1u << count) - 1u) << (voices & kFirstVoiceMask) & ((1u << kVoices) - 1u);
}

// The game's own call; the voices it starts take their samples from the second sound RAM when `lent`, else from the
// first. A voice busy with a sound that matters more is not started.
void callAndMark(Core &core, std::uint32_t entry, bool lent) {
  const std::uint32_t link = core.r[31];
  const std::uint32_t voices = entry == kPlaySound ? voicesOf(core, core.r[4] & 0xFu, core.r[5] & 0xFFu) : 0u;
  std::array<std::uint16_t, kVoices> before{};
  for (std::uint32_t voice = 0; voice < kVoices; ++voice) {
    if ((voices >> voice & 1u) != 0u) {
      before[voice] = core.mem_r16(kStartAddresses + voice * kVoiceStride);
      core.mem_w16(kStartAddresses + voice * kVoiceStride, kNotStarted);
    }
  }
  psx::cpu::callOriginalResumingToReturn(core, "coop::sound original", entry, link);
  std::uint32_t started = 0u;
  for (std::uint32_t voice = 0; voice < kVoices; ++voice) {
    const std::uint32_t address = kStartAddresses + voice * kVoiceStride;
    if ((voices >> voice & 1u) == 0u) {
      continue;
    }
    if (core.mem_r16(address) == kNotStarted) {
      core.mem_w16(address, before[voice]);
    } else {
      started |= 1u << voice;
    }
  }
  psx::audio::spu::startFromHostSamples(started, lent);
}

} // namespace

std::optional<std::string>
CounterpartSounds::load(std::uint32_t bank, std::span<const std::uint8_t> head, std::span<const std::uint8_t> samples) {
  std::size_t index = 0;
  while (index < kSoundMembers.size() && kSoundMembers[index].bank != bank) {
    ++index;
  }
  if (index == kSoundMembers.size() || head.size() < kSounds) {
    return lucent::format("sound bank {} is not a player's", bank);
  }
  const std::uint32_t vab = word(head, 0) & kOffsetMask;
  if (vab > head.size() || head.size() - vab < kTones || word(head, vab) != kVabMagic) {
    return lucent::format("sound bank {} has no VAB head", bank);
  }
  Bank &out = banks_[index];
  out.vab = vab;
  out.head.assign(head.begin(), head.end());
  out.samples.assign(samples.begin(), samples.end());
  const std::span<std::uint8_t> table = std::span(out.head).subspan(vab);
  const std::size_t sizes = kTones + static_cast<std::size_t>(halfword(table, kProgramsUsed)) * kTonesBytes;
  const std::uint32_t count = table[kSampleCount];
  if (table.size() < sizes + static_cast<std::size_t>(kSizeCount) * 2u ||
      samples.size() > kSoundRamBytes - kSampleBases[index]) {
    return lucent::format("sound bank {} does not hold its tables", bank);
  }
  std::uint32_t place = 0;
  for (std::uint32_t program = 0; program < kProgramCount; ++program) {
    const std::size_t at = kPrograms + static_cast<std::size_t>(program) * kProgramBytes;
    storeHalfword(table, at + kProgramPlace, place);
    storeHalfword(table, at + kProgramPlace + 2u, 0u);
    place += table[at] != 0u ? 1u : 0u;
  }
  std::uint32_t address = kSampleBases[index];
  for (std::uint32_t sample = 0; sample <= count; ++sample) {
    address += halfword(table, sizes + static_cast<std::size_t>(sample) * 2u) << kAddressShift;
    const std::size_t at = kPrograms + static_cast<std::size_t>(sample / 2u) * kProgramBytes;
    storeHalfword(table, at + kProgramSamples + static_cast<std::size_t>(sample % 2u) * 2u, address >> kAddressShift);
  }
  return std::nullopt;
}

void CounterpartSounds::uploadSamples() const {
  for (std::size_t index = 0; index < banks_.size(); ++index) {
    psx::audio::spu::writeHostSamples(kSampleBases[index], banks_[index].samples);
  }
}

const CounterpartSounds::Bank *CounterpartSounds::bank(std::uint32_t number) const {
  for (std::size_t index = 0; index < kSoundMembers.size(); ++index) {
    if (kSoundMembers[index].bank == number && !banks_[index].head.empty()) {
      return &banks_[index];
    }
  }
  return nullptr;
}

void CounterpartSounds::call(Core &core, std::uint32_t entry, bool playerTwo) const {
  // Bit 7 of the bank asks for a fixed loudness; 0xFF ends every sound.
  const std::uint32_t number = core.r[4] & 0xFFu;
  const Bank *own = playerTwo && number != 0xFFu ? bank(number & 0xFu) : nullptr;
  const std::uint32_t id = own != nullptr ? core.mem_r8(kVabIds + (number & 0xFu)) : kVabIdCount;
  if (id >= kVabIdCount) {
    callAndMark(core, entry, false);
    return;
  }
  // The head is read in the call alone. It stands where a body frame of player 2 does for its decompression.
  const std::uint32_t head = core.mem_r32(kBodyScratchWord);
  const std::uint32_t vab = head + own->vab;
  const LentBytes bytes(core, head, own->head);
  const LentWord list(core, kSoundLists + (number & 0xFu) * 4u, head + kSounds);
  const LentWord end(core, kSoundListEnds + (number & 0xFu) * 4u, vab);
  const LentWord vabHead(core, kVabHeads + id * 4u, vab);
  const LentWord programs(core, kVabPrograms + id * 4u, vab + kPrograms);
  const LentWord tones(core, kVabTones + id * 4u, vab + kTones);
  callAndMark(core, entry, true);
}

} // namespace x4::coop
