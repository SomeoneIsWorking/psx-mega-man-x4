// ARC layout adapted from MegaManX4Recomp `src/mods/mmx4_coop/assets.c` (MIT, mstan).
#include "counterpart.h"

#include "core.h"
#include "disc_file.h"
#include "executable_write_source.h"
#include "game.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <lucent/log.h>
#include <span>
#include <tuple>

namespace x4::coop {
namespace {

// ARC: u32 member count, u32 file size, then (u32 type, u32 bytes) per member; members from 0x800, each padded to
// a sector.
constexpr std::size_t kArcSector = 0x800u;
constexpr std::uint32_t kArcMaxMembers = 255u;
// Bytes at the start of the resident body left to the one frame lent there: the largest stream of either archive is
// under a decompression slot.
constexpr std::size_t kFrameRoom = 0x4000u;
constexpr std::size_t kMaxHeaderBytes = 0x100u;

std::uint32_t le32(std::span<const std::uint8_t> bytes, std::size_t offset) {
  return static_cast<std::uint32_t>(bytes[offset]) | (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
         (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) | (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

struct Member {
  std::uint32_t type = 0;
  std::span<const std::uint8_t> bytes;
};

std::optional<std::vector<Member>> arcMembers(std::span<const std::uint8_t> file) {
  if (file.size() < kArcSector || le32(file, 4) != file.size()) {
    return std::nullopt;
  }
  const std::uint32_t count = le32(file, 0);
  if (count > kArcMaxMembers) {
    return std::nullopt;
  }
  std::vector<Member> members;
  std::size_t cursor = kArcSector;
  for (std::uint32_t index = 0; index < count; ++index) {
    const std::size_t bytes = le32(file, 12 + index * 8u);
    if (cursor > file.size() || bytes > file.size() - cursor) {
      return std::nullopt;
    }
    members.push_back({.type = le32(file, 8 + index * 8u), .bytes = file.subspan(cursor, bytes)});
    cursor += (bytes + kArcSector - 1u) & ~(kArcSector - 1u);
  }
  if (cursor != file.size()) {
    return std::nullopt;
  }
  return members;
}

std::string archivePath(std::uint8_t character) {
  return lucent::format("ARC/PL{:02}_U.ARC", character);
}

std::vector<std::uint8_t> copy(std::span<const std::uint8_t> bytes) {
  return {bytes.begin(), bytes.end()};
}

void exchangeBytes(Core &core, std::uint32_t address, std::vector<std::uint8_t> &bytes) {
  std::vector<std::byte> guest(bytes.size());
  core.readBytes(address, guest);
  core.mem_write(address, bytes, psx::cpu::ExecutableWriteSource::Native);
  std::memcpy(bytes.data(), guest.data(), bytes.size());
}

} // namespace

std::optional<std::string>
Counterpart::load(Core &core, std::uint8_t resident, std::uint8_t other, std::uint8_t stage, std::uint8_t section) {
  loaded_ = false;
  identity_.reset();
  psx::cd::Disc &disc = core.game->disc;
  std::vector<std::uint8_t> residentFile;
  std::vector<std::uint8_t> otherFile;
  std::vector<std::uint8_t> paletteFile;
  const std::string residentPath = archivePath(resident);
  const std::string otherPath = archivePath(other);
  const std::string palettePath = lucent::format("ARC/COL{:02X}_{}{}.ARC", stage, section, other == 0u ? 'X' : 'Z');
  for (const auto &[path, out] : {std::pair{&residentPath, &residentFile},
                                  std::pair{&otherPath, &otherFile},
                                  std::pair{&palettePath, &paletteFile}}) {
    if (!psx::cd::readDiscFile(disc, path->c_str(), *out)) {
      return lucent::format("{} is not readable on the disc", *path);
    }
  }
  const std::optional<std::vector<Member>> residentMembers = arcMembers(residentFile);
  const std::optional<std::vector<Member>> otherMembers = arcMembers(otherFile);
  const std::optional<std::vector<Member>> paletteMembers = arcMembers(paletteFile);
  if (!residentMembers || !otherMembers || !paletteMembers) {
    return lucent::format("{}, {} or {} is not an archive", residentPath, otherPath, palettePath);
  }
  if (paletteMembers->empty() || (*paletteMembers)[kPaletteMember].type != kPaletteType ||
      (*paletteMembers)[kPaletteMember].bytes.size() != kPaletteBytes) {
    return lucent::format("{} member 0 is not a {}-byte palette", palettePath, kPaletteBytes);
  }
  if (kBodyMember >= residentMembers->size() || kBodyMember >= otherMembers->size()) {
    return lucent::format("{} or {} has no member {}", residentPath, otherPath, kBodyMember);
  }
  std::size_t bodyEnd = (*residentMembers)[kBodyMember].bytes.size();
  for (std::size_t index = 0; index < kLentMembers.size(); ++index) {
    const std::uint32_t member = kLentMembers[index].member;
    if (member >= residentMembers->size() || member >= otherMembers->size()) {
      return lucent::format("{} has no member {}", otherPath, member);
    }
    const std::span<const std::uint8_t> own = (*residentMembers)[member].bytes;
    const std::span<const std::uint8_t> lent = (*otherMembers)[member].bytes;
    lent_[index] = {.bytes = copy(lent), .bodyOffset = std::nullopt};
    if (lent.size() > own.size()) {
      if (bodyEnd < lent.size() + kFrameRoom) {
        return lucent::format("{} member {} ({} bytes) fits neither the resident member of {} nor the resident body",
                              otherPath,
                              member,
                              lent.size(),
                              own.size());
      }
      bodyEnd = (bodyEnd - lent.size()) & ~static_cast<std::size_t>(3u);
      lent_[index].bodyOffset = static_cast<std::uint32_t>(bodyEnd);
    }
  }
  for (const auto &[path, members, out] :
       {std::tuple{&otherPath, &*otherMembers, &ui_}, std::tuple{&residentPath, &*residentMembers, &residentUi_}}) {
    if (kUiMember >= members->size() || (*members)[kUiMember].type != kUiType ||
        (*members)[kUiMember].bytes.size() != kUiStrips * kArcSector) {
      return lucent::format("{} member {} is not the {}-strip UI texture", *path, kUiMember, kUiStrips);
    }
    *out = copy((*members)[kUiMember].bytes);
  }
  body_ = copy((*otherMembers)[kBodyMember].bytes);
  // The first graphics blob starts where the header of blob offsets ends.
  const std::size_t headerBytes = body_.size() < 4u ? 0u : le32(body_, 0);
  if (headerBytes == 0u || headerBytes % 4u != 0u || headerBytes > kMaxHeaderBytes || headerBytes > body_.size()) {
    return lucent::format("{} member {} has no table of graphics", otherPath, kBodyMember);
  }
  bodyHeader_ = copy(std::span<const std::uint8_t>(body_).first(headerBytes));
  for (const SoundMembers &sound : kSoundMembers) {
    if (sound.samples >= otherMembers->size()) {
      return lucent::format("{} has no member {}", otherPath, sound.samples);
    }
    if (const std::optional<std::string> refusal =
            sounds_.load(sound.bank, (*otherMembers)[sound.head].bytes, (*otherMembers)[sound.samples].bytes)) {
      return lucent::format("{}: {}", otherPath, *refusal);
    }
  }
  sounds_.uploadSamples();
  stagePalette_ = copy((*paletteMembers)[kPaletteMember].bytes);
  resetPalette();
  identity_ = Identity{.resident = resident, .stage = stage, .section = section};
  loaded_ = true;
  return std::nullopt;
}

void Counterpart::exchange(Core &core) {
  const std::uint32_t body = core.mem_r32(kBodyScratchWord);
  for (std::size_t index = 0; index < kLentMembers.size(); ++index) {
    Lent &lent = lent_[index];
    const std::uint32_t word = kLentMembers[index].scratchWord;
    if (!lent.bodyOffset) {
      exchangeBytes(core, core.mem_r32(word), lent.bytes);
      continue;
    }
    const std::uint32_t place = body + *lent.bodyOffset;
    exchangeBytes(core, place, lent.bytes);
    if (!exchanged_) {
      lent.residentWord = core.mem_r32(word);
    }
    core.mem_w32(word, exchanged_ ? lent.residentWord : place);
  }
  exchangeBytes(core, body, bodyHeader_);
  exchangeBytes(core, core.mem_r32(kPaletteScratchWord), palette_);
  exchanged_ = !exchanged_;
}

// The strip order is MegaManX4Recomp's `retain_ui` (layout 2: each column from y 176 to 240).
std::optional<UiPixel> Counterpart::uiPixel(std::int32_t x, std::int32_t y) const {
  const std::int32_t column = (x - kUiLeft) / kUiStripWidth;
  const std::int32_t strip = column * kUiStripsPerColumn + (y - kUiTop) / kUiStripRows;
  if (x < kUiLeft || y < kUiTop || strip >= static_cast<std::int32_t>(kUiStrips) ||
      y >= kUiTop + kUiStripsPerColumn * kUiStripRows) {
    return std::nullopt;
  }
  const std::size_t offset =
      static_cast<std::size_t>(strip) * kArcSector +
      static_cast<std::size_t>(((y - kUiTop) % kUiStripRows) * kUiStripWidth + (x - kUiLeft) % kUiStripWidth) * 2u;
  const auto halfword = [offset](const std::vector<std::uint8_t> &bytes) {
    return static_cast<std::uint16_t>(bytes[offset] | (bytes[offset + 1u] << 8));
  };
  return UiPixel{.lent = halfword(ui_), .resident = halfword(residentUi_)};
}

std::optional<Counterpart::Frame> Counterpart::frame(FrameKey key) const {
  constexpr std::uint32_t kOffsetMask = 0xFFFFFu;
  const std::span<const std::uint8_t> body(body_);
  const std::size_t blob = key.blob;
  const std::size_t index = key.index;
  const std::size_t headerEnd = le32(body, 0);
  // The blob runs to the next one, or to the body's end.
  bool named = false;
  std::size_t end = body.size();
  for (std::size_t word = 0; word < headerEnd; word += 4u) {
    const std::size_t other = le32(body, word);
    named = named || other == blob;
    if (other > blob && other < end) {
      end = other;
    }
  }
  if (!named || blob + (index + 1u) * 4u > end) {
    return std::nullopt;
  }
  const std::uint32_t word = le32(body, blob + index * 4u);
  const std::size_t start = blob + (word & kOffsetMask);
  if (start >= end) {
    return std::nullopt;
  }
  // The stream runs to the blob's next stream, or to the blob's end.
  std::size_t tableEnd = end;
  for (std::size_t entry = blob; entry + 4u <= tableEnd; entry += 4u) {
    const std::size_t other = blob + (le32(body, entry) & kOffsetMask);
    tableEnd = std::min(tableEnd, other);
    if (other > start && other < end) {
      end = other;
    }
  }
  if ((index + 1u) * 4u + (end - start) > kFrameRoom) {
    return std::nullopt;
  }
  return Frame{.word = word, .stream = copy(body.subspan(start, end - start))};
}

} // namespace x4::coop
