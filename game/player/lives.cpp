#include "player/lives.h"

#include "core.h"
#include "infinite_lives.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"

#include <cstdint>

namespace x4::lives {
namespace {

// Takes a life from the engine object's player_lives when no respawn is under way: below zero is the game over, else
// the stage starts again at its checkpoint.
constexpr std::uint32_t kRespawn = 0x800200D4u;
constexpr psx::game::LifeCount kLives{.address = 0x80172204u, .byte = true};

void respawn(Core *core) {
  const psx::game::SpareLife spare(*core, kLives);
  psx::cpu::callOriginalResumingToReturn(*core, "lives::respawn original", kRespawn, core->r[31]);
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kRespawn, "lives::respawn", respawn);
}

} // namespace x4::lives
