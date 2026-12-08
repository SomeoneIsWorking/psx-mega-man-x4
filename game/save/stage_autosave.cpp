// SPDX-License-Identifier: AGPL-3.0-or-later
#include "stage_autosave.h"

#include "core.h"
#include "enhancement_gate.h"
#include "enhancements.h"
#include "game.h"
#include "memcard.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"

#include <lucent/log.h>

#include <algorithm>
#include <optional>
#include <vector>

namespace x4::save {
namespace {

constexpr std::uint32_t kSavePromptInit = 0x80020B1Cu; // engine state 9 sub-state 0
constexpr std::uint32_t kClearObjects = 0x8001D134u;
constexpr std::uint32_t kFillSaveBuffer = 0x8001C07Cu;
constexpr std::uint32_t kWriteSave = 0x8001C4B4u; // (menu, ...) -> menu.result, 0 on success
constexpr std::uint32_t kReadSave = 0x8001CB24u; // (buffer, slot) reads the file's first 0x800 bytes
constexpr std::uint32_t kTitleCardInit = 0x8001AA98u; // title-mode card menu state 0
constexpr std::uint32_t kClearText = 0x8002A7D0u;
constexpr std::uint32_t kApplySave = 0x8001C210u; // the slot at the menu payload into the game's state
constexpr std::uint32_t kFadeOut = 0x800129F0u;
constexpr std::uint32_t kCardStatus = 0x8001CDE4u; // (port) -> 0 when a card answers

constexpr std::uint32_t kEngine = 0x801721C0u;
constexpr std::uint32_t kEngineSubState = kEngine + 1u;
constexpr std::uint32_t kEngineStepBytes = kEngine + 0x1Fu; // cleared with +0x24 by the prompt's init
constexpr std::uint32_t kEngineMenuHandle = kEngine + 0x24u;
constexpr std::uint8_t kLoadedSubState = 5; // 0x8001B4E4: after the fade, engine state 1 sub-state 6
constexpr std::uint8_t kDeclinedSubState = 4; // 0x80020D3C: cursor 0 enters engine state 3
constexpr std::uint32_t kCursor = 0x80141BDFu;

// The card menu's object (0x801721B0): +0 the save buffer, +6 the card slot, +8 the result; 0x801721BC its payload.
constexpr std::uint32_t kMenu = 0x801721B0u;
constexpr std::uint32_t kMenuSlot = kMenu + 6u;
constexpr std::uint32_t kMenuResult = kMenu + 8u;
constexpr std::uint32_t kMenuChosenSlot = 0x801721B7u;
constexpr std::uint32_t kMenuPayload = 0x801721BCu;
constexpr std::uint32_t kBufferBase = 0x8015D9C8u; // holds the save buffer's address
constexpr std::uint32_t kPayloadOffset = 0x200u; // the first slot; a slot is 0x2A bytes, three to a file
constexpr std::uint32_t kSlotBytes = 0x2Au;
constexpr std::uint32_t kSlots = 3;
constexpr std::uint8_t kEmptySlot = 0xFFu; // a slot's first byte

// The slot the autosave last wrote while the card still holds that save.
std::optional<std::uint32_t> ownSlot(Core &core, const std::vector<std::uint8_t> &onCard) {
  const std::optional<std::vector<std::uint8_t>> newest = core.game->cardAutosave.newestBytes();
  if (!newest || newest->size() != onCard.size()) {
    return std::nullopt;
  }
  for (std::uint32_t slot = 0; slot < kSlots; ++slot) {
    const std::uint32_t first = kPayloadOffset + slot * kSlotBytes;
    if (*(onCard.begin() + first) != kEmptySlot &&
        std::equal(onCard.begin() + first, onCard.begin() + first + kSlotBytes, newest->begin() + first)) {
      return slot;
    }
  }
  return std::nullopt;
}

bool readCard(Core &core, std::vector<std::uint8_t> &onCard) {
  Memcard &card = core.game->memcard;
  const int block = card.dirFind(kFileName);
  onCard.assign(kFileBytes, 0);
  return block >= 0 && card.readFile(block, 0, onCard);
}

// The save slot the autosave writes: the one it wrote last, else the first empty one. None when the card holds a
// player's save in every slot.
std::optional<std::uint32_t> slotFor(Core &core) {
  std::vector<std::uint8_t> onCard;
  if (!readCard(core, onCard)) {
    return core.game->memcard.dirFind(kFileName) < 0 ? std::optional<std::uint32_t>(0u) : std::nullopt;
  }
  if (const std::optional<std::uint32_t> own = ownSlot(core, onCard)) {
    return own;
  }
  for (std::uint32_t slot = 0; slot < kSlots; ++slot) {
    if (onCard[kPayloadOffset + slot * kSlotBytes] == kEmptySlot) {
      return slot;
    }
  }
  return std::nullopt;
}

void promptInit(Core *core) {
  Core &c = *core;
  const std::uint32_t link = c.r[31];
  const std::optional<std::uint32_t> slot = psx::config::enh(autosaveCvar()) ? slotFor(c) : std::nullopt;
  if (!slot) {
    psx::cpu::callOriginalResumingToReturn(c, "stage_autosave::promptInit original", kSavePromptInit, link);
    return;
  }
  psx::cpu::callGuestNow(c, __func__, kClearObjects);
  c.mem_w8(kCursor, 0);
  c.mem_w8(kEngineStepBytes, 0);
  c.mem_w8(kEngineMenuHandle, 0);

  // What the card menu does before a slot is saved: its buffer cleared, the card's file read in, or the three slots
  // of a new file marked empty (0x80019D04, 0x8001989C).
  const std::uint32_t buffer = c.mem_r32(kBufferBase);
  for (std::uint32_t offset = 0; offset < kFileBytes; offset += 4) {
    c.mem_w32(buffer + offset, 0);
  }
  c.mem_w32(kMenu, buffer);
  c.mem_w8(kMenuSlot, 0);
  c.mem_w8(kMenuResult, 0);
  const std::uint32_t payload = buffer + kPayloadOffset;
  if (c.game->memcard.dirFind(kFileName) >= 0) {
    psx::cpu::callGuestNow(c, __func__, kReadSave, buffer, 0u);
  } else {
    for (std::uint32_t k = 0; k < kSlots; ++k) {
      c.mem_w8(payload + k * kSlotBytes, kEmptySlot);
    }
  }
  c.mem_w32(kMenuPayload, payload + *slot * kSlotBytes);
  psx::cpu::callGuestNow(c, __func__, kFillSaveBuffer);

  if (psx::cpu::callGuestNowResult(c, __func__, kCardStatus, 0u) != 0u) {
    lucent::warn("x4-autosave", "no memory card answers on slot 1; the stage clear is not saved");
  } else {
    psx::cpu::callGuestNow(c, __func__, kWriteSave, kMenu);
    if (c.mem_r8(kMenuResult) != 0u) {
      lucent::warn("x4-autosave", "the retail save routine failed with {}", c.mem_r8(kMenuResult));
    } else {
      c.game->cardAutosave.kept(kFileName, kFileBytes);
    }
  }
  c.mem_w8(kEngineSubState, kDeclinedSubState);
  c.r[31] = link;
}

// Title-mode card menu, state 0 (0x8001AA98), entered by the title's CONTINUE > "load data from the memory card": with
// an autosave on the card it loads that slot as the menu's confirm step does (0x8001B388) and leaves through the
// menu's own final state (0x8001B4E4, sub-state 5), skipping the card and slot screens.
void continueInit(Core *core) {
  Core &c = *core;
  const std::uint32_t link = c.r[31];
  std::vector<std::uint8_t> onCard;
  std::optional<std::uint32_t> slot;
  if (psx::config::enh(autosaveCvar()) && readCard(c, onCard)) {
    slot = ownSlot(c, onCard);
  }
  if (!slot) {
    psx::cpu::callOriginalResumingToReturn(c, "stage_autosave::continueInit original", kTitleCardInit, link);
    return;
  }
  psx::cpu::callGuestNow(c, __func__, kClearText);
  const std::uint32_t buffer = c.mem_r32(kBufferBase);
  for (std::uint32_t offset = 0; offset < kFileBytes; offset += 4) {
    c.mem_w32(buffer + offset, 0);
  }
  c.mem_w32(kMenu, buffer);
  c.mem_w8(kMenuSlot, 0);
  c.mem_w8(kMenuResult, 0);
  psx::cpu::callGuestNow(c, __func__, kReadSave, buffer, 0u);
  c.mem_w32(kMenuPayload, buffer + kPayloadOffset + *slot * kSlotBytes);
  c.mem_w8(kMenuChosenSlot, static_cast<std::uint8_t>(*slot));
  c.mem_w8(kCursor, 0);
  psx::cpu::callGuestNow(c, __func__, kApplySave);
  psx::cpu::callGuestNow(c, __func__, kClearText);
  psx::cpu::callGuestNow(c, __func__, kFadeOut, 8u);
  c.mem_w8(kEngineSubState, kLoadedSubState);
  c.r[31] = link;
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kSavePromptInit, "stage_autosave::promptInit", promptInit);
  psx::cpu::installNativeOverride(core, kTitleCardInit, "stage_autosave::continueInit", continueInit);
}

} // namespace x4::save
