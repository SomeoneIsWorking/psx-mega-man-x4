#include "player_two.h"

#include "core.h"

#include "executable_write_source.h"

#include <cstddef>
#include <cstring>
#include <span>
#include <utility>

namespace x4::coop {
namespace {

constexpr std::size_t totalSize(std::span<const Block> blocks) {
  std::size_t total = 0;
  for (const Block &block : blocks) {
    total += block.size;
  }
  return total;
}

void exchangeBlocks(Core &core, std::span<const Block> blocks, std::span<std::uint8_t> bytes) {
  std::vector<std::byte> guest;
  for (const Block &block : blocks) {
    guest.resize(block.size);
    core.readBytes(block.address, guest);
    const std::span<std::uint8_t> own = bytes.first(block.size);
    core.mem_write(block.address, own, psx::cpu::ExecutableWriteSource::Native);
    std::memcpy(own.data(), guest.data(), block.size);
    bytes = bytes.subspan(block.size);
  }
}

} // namespace

PlayerTwo::PlayerTwo() : bytes_(totalSize(kPlayerBlocks), 0u), effects_(totalSize(kEffectPools), 0u) {}

void PlayerTwo::exchange(Core &core) {
  exchangeBlocks(core, kPlayerBlocks, bytes_);
}

void PlayerTwo::exchangeEffects(Core &core) {
  exchangeBlocks(core, kEffectPools, effects_);
}

void PlayerTwo::clear() {
  bytes_.assign(bytes_.size(), 0u);
  clearEffects();
}

void PlayerTwo::clearEffects() {
  effects_.assign(effects_.size(), 0u);
}

std::uint8_t PlayerTwo::body8(std::uint32_t offset) const {
  return bytes_[offset];
}

std::int16_t PlayerTwo::body16(std::uint32_t offset) const {
  return static_cast<std::int16_t>(bytes_[offset] | (bytes_[offset + 1] << 8));
}

void PlayerTwo::setLife(std::uint8_t life) {
  bytes_[kLife] = static_cast<std::uint8_t>((bytes_[kLife] & 0x80u) | (life & 0x7Fu));
}

void PlayerTwo::save(psx::platform::BlobWriter &out) const {
  out.blob(bytes_);
  out.blob(effects_);
}

bool PlayerTwo::load(psx::platform::BlobReader &in) {
  std::vector<std::uint8_t> bytes;
  std::vector<std::uint8_t> effects;
  if (!in.blob(bytes) || !in.blob(effects) || bytes.size() != bytes_.size() || effects.size() != effects_.size()) {
    return false;
  }
  bytes_ = std::move(bytes);
  effects_ = std::move(effects);
  return true;
}

bool PlayerTwo::alive() const {
  return body8(0) != 0u && (body8(kLife) & 0x7Fu) != 0u && body8(kState) < kFirstDeadState;
}

} // namespace x4::coop
