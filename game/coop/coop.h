// coop.h — drop-in/drop-out player 2: Start on pad 2 joins and leaves while a stage is playing
// (docs/plans/0046-drop-in-co-op.md). Player 2 plays only while player 1 is in free play; through doors,
// scripts, deaths and stage loads it is withdrawn and rejoins beside player 1. With nobody joined every override
// runs only the retail body.
#pragma once

#include "counterpart.h"
#include "player_two.h"
#include "player_two_hud.h"
#include "ui_tiles.h"
#include "vram_rect_queue.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class Core;

namespace x4::coop {

// Retail functions the co-op owner wraps or calls.
inline constexpr std::uint32_t kGameplayTick = 0x80021158u; // engine state 6 per-field update
inline constexpr std::uint32_t kPlayerInit = 0x80035240u;   // spawns g_Player from the engine's character
inline constexpr std::uint32_t kOtReset = 0x800241E8u;      // draw pass: empties the OT buckets before the player
inline constexpr std::uint32_t kEnemyContact = 0x8002D9BCu; // an enemy body against the player; v0 1 on a hit
inline constexpr std::uint32_t kShotHit = 0x8002DD04u;      // the player's shots against an enemy; v0 the hit
inline constexpr std::uint32_t kFollowY = 0x80027A5Cu;      // camera follow, reads the player's y pixels
inline constexpr std::uint32_t kFollowX = 0x80027AACu;      // camera follow, reads the player's x pixels

// A player's graphics in VRAM (0x140,0): the body in rows 0-31, and X's special weapons and the Soul Body's double in
// 32-95. Player 2's are the same rows further down, clear of those player 1 uses: X's below Zero's body, Zero's below
// X's weapons. Its CLUTs are the eight rows below the character rows 480-487 (VRAM 0,488).
inline constexpr std::uint16_t kPlayerTilePage = 0x05u;
inline constexpr std::int32_t kTileRows = 16;
inline constexpr std::int32_t kZeroRows = 32;
inline constexpr std::int32_t kXRows = 96;
constexpr std::int32_t playerTwoRowsDown(bool isX) {
  return isX ? kZeroRows : kXRows;
}
inline constexpr std::int32_t kCharacterClutRow = 480;
inline constexpr std::int32_t kClutRows = 8;
inline constexpr std::int32_t kClutWidth = 256;
inline constexpr std::uint16_t kClutRowsShift = kClutRows << 6; // CLUT word y is bits 6-14
inline constexpr std::int32_t kSpawnOffset = 24;                // pixels right of player 1 at a first join

// Player 2's copy of a character CLUT word: the rows below the character rows.
constexpr std::uint16_t playerTwoClut(std::uint16_t clut) {
  const std::int32_t row = (clut >> 6) & 0x1FF;
  const bool character = (clut & 0x8000u) == 0u && row >= kCharacterClutRow && row < kCharacterClutRow + kClutRows;
  return character ? static_cast<std::uint16_t>(clut + kClutRowsShift) : clut;
}

// Where player 2 is in its lifecycle.
enum class Seat : std::uint8_t {
  Absent,    // nobody on pad 2
  Playing,   // projected each field, drawn, hit and followed
  Dying,     // the retail death state runs, drawn but not hit
  Withdrawn, // held off stage until player 1 is back in free play
};

// A camera follow helper and the player body field it reads.
struct FollowAxis {
  std::uint32_t entry;
  std::uint32_t pixels;
};

class Coop final {
public:
  void tick(Core &core);
  void playerInit(Core &core);
  void drawPlayerTwo(Core &core);
  void retryHit(Core &core, std::uint32_t entry);
  void follow(Core &core, const FollowAxis &axis);
  // Player 2's gauge, from the HUD pass owner after the retail HUD.
  void drawHud(Core &core);
  // An object's next graphic while player 2 is projected (0x80015ECC): the body, a weapon or the double.
  void uploadGraphics(Core &core, std::uint32_t object, const vram_rect::RectOrigin &origin);

  // The game's sound calls: player 2's sounds are his own character's.
  void sound(Core &core, std::uint32_t entry);

  // Debug: player 2's life, to reach its death; the reply answers the client.
  std::string setLife(std::uint8_t life);

  // Player 2 in a machine state. `load` stages it before RAM is back and `restored` puts it in the session; a state
  // without player 2 brings a player who is in now back beside player 1.
  void save(psx::platform::BlobWriter &out) const;
  bool load(psx::platform::BlobReader &in, std::string &error);
  void loadNone() {
    staged_.reset();
  }
  void restored(Core &core);

  Seat seat() const {
    return seat_;
  }
  // Player 2 stands in the guest's player object.
  bool projected() const {
    return projected_;
  }

private:
  class Projection;
  void join(Core &core, std::uint32_t link);
  // Places player 2 at player 1 through the retail player init; false when its assets are not on the disc.
  struct Placement {
    std::int32_t offsetX; // pixels right of player 1
    bool first;           // a join, which takes player 1's weapons
  };
  bool spawn(Core &core, std::uint32_t link, Placement placement);
  bool loadCounterpart(Core &core);
  void uploadPalette(Core &core);
  void leave(const char *why);
  void withdraw(const char *why, bool fullLife);
  void enter(Seat seat);
  void pass(Core &core, std::uint32_t link);
  bool offView(Core &core) const;
  void drawRemapped(Core &core, std::uint32_t object, std::uint32_t link);

  PlayerTwo two_;
  Counterpart counterpart_;
  UiTiles tiles_;
  Seat seat_ = Seat::Absent;
  std::uint32_t seatFields_ = 0; // fields since the seat changed, or player 2 last stood in view
  bool fullLifeOnReturn_ = false;
  bool joinRequested_ = false;
  bool projected_ = false;

  struct Staged {
    PlayerTwo two;
    std::vector<std::uint8_t> palette;
    Seat seat = Seat::Absent;
    std::uint32_t seatFields = 0;
    bool fullLifeOnReturn = false;
  };
  std::optional<Staged> staged_;
};

void registerOverrides(Core &core);

} // namespace x4::coop
