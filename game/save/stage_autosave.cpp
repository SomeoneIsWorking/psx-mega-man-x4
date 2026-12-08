// SPDX-License-Identifier: AGPL-3.0-or-later
#include "stage_autosave.h"

#include "core.h"
#include "enhancement_gate.h"
#include "enhancements.h"
#include "game.h"
#include "guest_call.h"
#include "memcard.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"

#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <optional>
#include <vector>

namespace x4::save {
namespace {

constexpr std::uint32_t kSavePromptInit = 0x80020B1Cu; // engine state 9 sub-state 0
constexpr std::uint32_t kClearObjects = 0x8001D134u;
constexpr std::uint32_t kFillSaveBuffer = 0x8001C07Cu; // the slot at kMenuPayload from the game's state; mirrors it
constexpr std::uint32_t kWriteSave = 0x8001C4B4u; // (menu) -> menu.result, 0 on success
constexpr std::uint32_t kCardStatus = 0x8001CDE4u; // (port) -> 0 when a card answers
constexpr std::uint32_t kTitleMenuInit = 0x8001D7D0u; // title object state 6 sub-state 0
constexpr std::uint32_t kContinueInit = 0x8001EC90u; // title object state 7 sub-state 0: the choice screen's set-up

constexpr std::uint32_t kEngine = 0x801721C0u;
constexpr std::uint32_t kEngineSubState = kEngine + 1u;
constexpr std::uint32_t kEngineStepBytes = kEngine + 0x1Fu; // cleared with +0x24 by the prompt's init
constexpr std::uint32_t kEngineMenuHandle = kEngine + 0x24u;
constexpr std::uint8_t kDeclinedSubState = 4; // 0x80020D3C: cursor 0 enters engine state 3
constexpr std::uint32_t kCursor = 0x80141BDFu;

// Title object: +0 state, +1 sub-state, +2 the item (0 GAME START, 1 CONTINUE, 2 OPTION).
constexpr std::uint32_t kTitleObject = 0x80173C70u;
constexpr std::uint32_t kTitleSubState = 1;
constexpr std::uint32_t kTitleItem = 2;
constexpr std::uint8_t kContinueItem = 1;
constexpr std::uint8_t kUseCurrentDataSubState = 2; // 0x8001EE08: bytes 0x800F1D90 into the game, engine state 1
constexpr std::uint32_t kCurrentData = 0x800F1D90u;

// The card menu's object: +0 the save buffer, +6 the card slot, +8 the result; 0x801721BC the slot's payload.
constexpr std::uint32_t kMenu = 0x801721B0u;
constexpr std::uint32_t kMenuSlot = kMenu + 6u;
constexpr std::uint32_t kMenuResult = kMenu + 8u;
constexpr std::uint32_t kMenuPayload = 0x801721BCu;
constexpr std::uint32_t kBufferBase = 0x8015D9C8u; // holds the save buffer's address
constexpr std::uint32_t kPayloadOffset = 0x200u; // the first slot; a slot is 0x2A bytes, three to a file
constexpr std::uint32_t kSlotBytes = 0x2Au;
constexpr std::uint32_t kSlots = 3;
constexpr std::uint8_t kEmptySlot = 0xFFu; // a slot's first byte

bool enabled() {
  return psx::config::enh(autosaveCvar());
}

// The card file as the player left it.
struct CardFile {
  int block = -1;
  std::array<std::uint8_t, 128> entry{};
  std::vector<std::uint8_t> bytes;

  static CardFile remember(Memcard &card) {
    CardFile file;
    file.block = card.dirFind(kFileName);
    if (file.block >= 0) {
      file.bytes.assign(kFileBytes, 0);
      if (!card.readFrame(static_cast<std::uint32_t>(file.block), file.entry.data()) ||
          !card.readFile(file.block, 0, file.bytes)) {
        file.block = -1;
      }
    }
    return file;
  }

  // The card as it was before the save routine wrote it.
  void restore(Memcard &card) const {
    const int now = card.dirFind(kFileName);
    if (now < 0) {
      return;
    }
    if (block >= 0) {
      card.writeFile(block, 0, bytes);
      card.writeFrame(static_cast<std::uint32_t>(block), entry.data());
    } else {
      const std::vector<std::uint8_t> blank = Memcard::formattedDirectory();
      card.writeFrame(static_cast<std::uint32_t>(now), blank.data() + static_cast<std::size_t>(now) * entry.size());
    }
  }
};

// A save file as the one slot it was written for, in slot 0 of an otherwise empty file: the one form every copy has,
// whichever slot the player or the autosave wrote.
std::vector<std::uint8_t> asSlotZero(const std::vector<std::uint8_t> &file, std::uint32_t slot) {
  std::vector<std::uint8_t> out = file;
  const auto saved = file.begin() + kPayloadOffset + slot * kSlotBytes;
  std::copy(saved, saved + kSlotBytes, out.begin() + kPayloadOffset);
  for (std::uint32_t k = 1; k < kSlots; ++k) {
    const auto first = out.begin() + kPayloadOffset + k * kSlotBytes;
    std::fill(first, first + kSlotBytes, std::uint8_t{0});
    *first = kEmptySlot;
  }
  return out;
}

bool cardHoldsSave(Core &core) {
  Memcard &card = core.game->memcard;
  const int block = card.dirFind(kFileName);
  std::vector<std::uint8_t> bytes(kFileBytes);
  if (block < 0 || !card.readFile(block, 0, bytes)) {
    return false;
  }
  for (std::uint32_t k = 0; k < kSlots; ++k) {
    if (bytes[kPayloadOffset + k * kSlotBytes] != kEmptySlot) {
      return true;
    }
  }
  return false;
}

void stageClearPrompt(Core *core) {
  Core &c = *core;
  const std::uint32_t link = c.r[31];
  if (!enabled()) {
    psx::cpu::callOriginalResumingToReturn(c, "stage_autosave::stageClearPrompt original", kSavePromptInit, link);
    return;
  }
  StageAutosave &state = session(c).stageAutosave;
  psx::cpu::callGuestNow(c, __func__, kClearObjects);
  c.mem_w8(kCursor, 0);
  c.mem_w8(kEngineStepBytes, 0);
  c.mem_w8(kEngineMenuHandle, 0);

  // A fresh file image, as the card menu leaves a new file before a slot is saved (0x80019D04): all three slots empty.
  const std::uint32_t buffer = c.mem_r32(kBufferBase);
  for (std::uint32_t offset = 0; offset < kFileBytes; offset += 4) {
    c.mem_w32(buffer + offset, 0);
  }
  for (std::uint32_t k = 0; k < kSlots; ++k) {
    c.mem_w8(buffer + kPayloadOffset + k * kSlotBytes, kEmptySlot);
  }
  c.mem_w32(kMenu, buffer);
  c.mem_w32(kMenuPayload, buffer + kPayloadOffset);
  c.mem_w8(kMenuSlot, 0);
  c.mem_w8(kMenuResult, 0);
  psx::cpu::callGuestNow(c, __func__, kFillSaveBuffer);

  if (psx::cpu::callGuestNowResult(c, __func__, kCardStatus, 0u) != 0u) {
    lucent::warn("x4-autosave", "no memory card answers on slot 1; the stage clear is not saved");
  } else {
    Memcard &card = c.game->memcard;
    const CardFile before = CardFile::remember(card);
    state.writing = true;
    psx::cpu::callGuestNow(c, __func__, kWriteSave, kMenu);
    state.writing = false;
    std::vector<std::uint8_t> written(kFileBytes);
    const int block = card.dirFind(kFileName);
    const bool read = c.mem_r8(kMenuResult) == 0u && block >= 0 && card.readFile(block, 0, written);
    before.restore(card);
    if (read) {
      c.game->cardAutosave.keptBytes(kFileName, written);
    } else {
      lucent::warn("x4-autosave", "the retail save routine failed with {}", c.mem_r8(kMenuResult));
    }
  }
  c.mem_w8(kEngineSubState, kDeclinedSubState);
  c.r[31] = link;
}

// Every retail save routine run for the player becomes a copy, so CONTINUE knows the newest of both kinds.
void writeSave(Core *core) {
  Core &c = *core;
  const std::uint32_t link = c.r[31];
  psx::cpu::callOriginalResumingToReturn(c, "stage_autosave::writeSave original", kWriteSave, link);
  if (!enabled() || session(c).stageAutosave.writing || c.mem_r8(kMenuResult) != 0u) {
    return;
  }
  const std::uint32_t buffer = c.mem_r32(kMenu);
  const std::uint32_t payload = c.mem_r32(kMenuPayload);
  Memcard &card = c.game->memcard;
  const int block = card.dirFind(kFileName);
  std::vector<std::uint8_t> bytes(kFileBytes);
  if (payload < buffer + kPayloadOffset || (payload - buffer - kPayloadOffset) / kSlotBytes >= kSlots || block < 0 ||
      !card.readFile(block, 0, bytes)) {
    return;
  }
  c.game->cardAutosave.keptBytes(kFileName, asSlotZero(bytes, (payload - buffer - kPayloadOffset) / kSlotBytes), false);
}

// The title menu opens on CONTINUE when there is a save to continue.
void titleMenuInit(Core *core) {
  Core &c = *core;
  const std::uint32_t object = c.r[4];
  const std::uint32_t link = c.r[31];
  psx::cpu::callOriginalResumingToReturn(c, "stage_autosave::titleMenuInit original", kTitleMenuInit, link);
  // The card is opened (and its path known to the autosave owner) by the first access, so the card is read first.
  const bool onCard = enabled() && cardHoldsSave(c);
  const bool have = onCard || (enabled() && c.game->cardAutosave.newestBytes().has_value());
  if (have) {
    c.mem_w8(object + kTitleItem, kContinueItem);
  }
}

// CONTINUE with a newest copy: its slot becomes the game's "current data" and the title object skips to the retail "use
// the current data" step (0x8001EE08), which loads it and starts the game, so neither the choice screen nor the card
// menu shows. The step runs on the next field, not inside this call: it starts the engine task.
void continueInit(Core *core) {
  Core &c = *core;
  const std::uint32_t link = c.r[31];
  const std::optional<std::vector<std::uint8_t>> newest = c.game->cardAutosave.newestBytes();
  if (!enabled() || !newest || newest->size() < kPayloadOffset + kSlotBytes) {
    psx::cpu::callOriginalResumingToReturn(c, "stage_autosave::continueInit original", kContinueInit, link);
    return;
  }
  for (std::uint32_t i = 0; i < kSlotBytes; ++i) {
    c.mem_w8(kCurrentData + i, (*newest)[kPayloadOffset + i]);
  }
  c.mem_w8(kCursor, 0);
  c.mem_w8(kTitleObject + kTitleSubState, kUseCurrentDataSubState);
  c.r[31] = link;
}

} // namespace

void StageAutosave::registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kSavePromptInit, "stage_autosave::stageClearPrompt", stageClearPrompt);
  psx::cpu::installNativeOverride(core, kWriteSave, "stage_autosave::writeSave", writeSave);
  psx::cpu::installNativeOverride(core, kTitleMenuInit, "stage_autosave::titleMenuInit", titleMenuInit);
  psx::cpu::installNativeOverride(core, kContinueInit, "stage_autosave::continueInit", continueInit);
}

} // namespace x4::save
