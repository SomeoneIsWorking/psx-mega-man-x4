// SPDX-License-Identifier: AGPL-3.0-or-later
// void_out.h — Instant Deaths Void Out: pits, spikes, crushers and the chaser's screen edge take some health and put
// the player back on ground they stood on (docs/plans/0081-instant-deaths-void-out.md).
#pragma once

#include "player/terrain.h"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

class Core;

namespace x4::void_out {

enum class Cause : std::uint8_t { None, Pit, Spikes, Crushed, Wall, Edge };

// The last places a body stood, oldest first, at least a stride apart.
class SafeGround final {
public:
  void remember(WorldPoint place);
  void drop(WorldPoint place);
  void clear() {
    places_.clear();
  }
  [[nodiscard]] const std::vector<WorldPoint> &places() const {
    return places_;
  }

private:
  std::vector<WorldPoint> places_;
};

class VoidOut final {
public:
  // The player's per-frame damage check (0x80033BC8, $a0 the body), where every death starts.
  void checkDamage(Core &core);
  // A routine outside that check which kills the player at once by writing their life.
  void guardKill(Core &core, std::uint32_t entry, Cause cause);

private:
  // What one player's deaths go by.
  struct Seat {
    SafeGround ground;
    SafeGround armorGround;       // where the ride armor they sit in stood
    std::uint16_t part = 0xFFFFu; // the stage and part the places are of
    Cause pending = Cause::None;
    int sinceVoid = 0; // frames since the last void-out, up to kSettled
    WorldPoint lastPlace;
  };
  // The camera on its way back to the player.
  struct Pan {
    int frames = 0; // left at most; 0 none
    std::uint8_t step = 0;
  };

  Seat &seat(Core &core);
  Cause causeOf(Core &core, Seat &seat, std::uint32_t body) const;
  void remember(Core &core, Seat &seat, std::uint32_t body);
  // The player is back in play with `life` left; false where nothing is safe and nobody can be put back.
  bool putBack(Core &core, Seat &seat, std::uint32_t body, Cause cause, std::uint8_t life);
  std::optional<WorldPoint> choose(Core &core, Seat &seat, SafeGround &ground, std::uint32_t object, Cause cause) const;
  std::optional<WorldPoint> inView(Core &core, std::uint32_t object, Cause cause) const;
  void standAt(Core &core, std::uint32_t body, WorldPoint place, std::uint8_t life);
  void toCheckpoint(Core &core, std::uint32_t body, std::uint8_t life);
  void startPan(Core &core);
  void pan(Core &core, std::uint32_t body);
  void holdChaser(Core &core, std::uint32_t body);

  std::array<Seat, 2> seats_;
  Pan pan_;
  int chaserHold_ = 0; // frames the chaser may still hang in view over missing ground
};

void registerOverrides(Core &core);

} // namespace x4::void_out
