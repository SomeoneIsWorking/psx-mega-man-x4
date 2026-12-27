#include "runtime/controls.h"

#include "core.h"
#include "debug/stage_warp.h"
#include "host_input.h"
#include "title/player_object.h"

#include <SDL3/SDL_scancode.h>

#include <array>
#include <cstdint>

namespace x4 {
namespace {

using namespace psx::input;

// The game's own button map stays at retail's (game_options), so a button is always the action named here.
// A prompt shows the first action of its button that has a key; the prompts stand in menus, so Back comes before
// the buster. With a special weapon chosen Attack fires it and Triangle the X-Buster (0x80037104); for Zero Triangle is
// a learned move.
constexpr std::array kLayout{
    KeyBinding{"back", "Back", kButtonTriangle, {SDL_SCANCODE_BACKSPACE}, {}},
    KeyBinding{
        "jump", "Jump, Confirm", kButtonCross, {SDL_SCANCODE_SPACE, SDL_SCANCODE_K, SDL_SCANCODE_Z}, {kPadSouth}},
    KeyBinding{"attack", "Attack, Charge", kButtonSquare, {SDL_SCANCODE_J, SDL_SCANCODE_X}, {kPadWest}},
    KeyBinding{"dash",
               "Dash",
               kButtonCircle,
               {SDL_SCANCODE_LSHIFT, SDL_SCANCODE_L, SDL_SCANCODE_C},
               {kPadRightShoulder, kPadEast}},
    KeyBinding{
        "special_weapon", "X-Buster, Learned Move", kButtonTriangle, {SDL_SCANCODE_I, SDL_SCANCODE_V}, {kPadNorth}},
    KeyBinding{"giga_attack", "Giga Attack", kButtonR2, {SDL_SCANCODE_U, SDL_SCANCODE_F}, {kPadLeftShoulder}},
    KeyBinding{"next_weapon", "Next Weapon", kButtonR1, {SDL_SCANCODE_E}, {kPadRightTrigger}},
    KeyBinding{"previous_weapon", "Previous Weapon", kButtonL1, {SDL_SCANCODE_Q}, {kPadLeftTrigger}},
    KeyBinding{"pause",
               "Pause, Skip",
               kButtonStart,
               {SDL_SCANCODE_RETURN, SDL_SCANCODE_P, SDL_SCANCODE_KP_ENTER},
               {kPadStart}},
};

// Jump and Dash Jump side by side under the thumb: one finger holds one button, and the dash held into a jump is what a
// jump mostly is. Next Weapon and the Giga Attack come up once he has them, and Confirm and Back take the first places
// outside a stage. All stand in the margin beside the 4:3 picture of a 20:9 phone, 2.5 units wide, where no gauge is.
enum Touch : std::uint8_t {
  DashJump,
  Jump,
  Attack,
  Dash,
  SpecialWeapon,
  GigaAttack,
  NextWeapon,
  Pause,
  Confirm,
  Back,
  Count
};

constexpr std::array<TouchButton, Touch::Count> kTouch{{
    {"dash_jump", "dash_jump", kButtonCross | kButtonCircle, TouchCorner::BottomRight, 0.68F, 0.8F, 1.35F},
    {"jump", "jump", kButtonCross, TouchCorner::BottomRight, 1.93F, 0.65F, 1.15F},
    {"attack", "fire", kButtonSquare, TouchCorner::BottomRight, 1.9F, 1.85F, 1.2F},
    {"dash", "dash", kButtonCircle, TouchCorner::BottomRight, 0.65F, 2.1F, 1.15F},
    {"special_weapon", "powers", kButtonTriangle, TouchCorner::BottomRight, 1.75F, 3.0F, 1.0F},
    {"giga_attack", "power4", kButtonR2, TouchCorner::BottomRight, 0.55F, 3.2F, 0.9F},
    {"next_weapon", "swap", kButtonR1, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F},
    {"pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    {"confirm", "confirm", kButtonCross, TouchCorner::BottomRight, 0.68F, 0.8F, 1.35F},
    {"back", "back", kButtonTriangle, TouchCorner::BottomRight, 1.93F, 0.65F, 1.15F},
}};

constexpr std::uint32_t bit(Touch button) {
  return 1u << button;
}

// PlayerObj, beside what auto_charge.cpp reads.
constexpr std::uint32_t kWeapon = 0x93u;      // 0 the X-Buster
constexpr std::uint32_t kArmour = 0xA7u;      // bit 1 the body part, which has the giga attack
constexpr std::uint32_t kGigaEnergy = 0xA8u;  // the giga attack's meter
constexpr std::uint32_t kBossWeapons = 0xB9u; // a bit for each boss beaten
constexpr std::uint8_t kBodyPart = 2;
constexpr std::uint8_t kGigaFull = 0x30;

} // namespace

psx::input::KeyLayout keyLayout() {
  return kLayout;
}

psx::input::TouchLayout touchLayout() {
  return {.buttons = kTouch};
}

std::uint32_t touchButtonsShown(Core &core) {
  const std::uint32_t engine = StageWarp::kEngine;
  if (core.mem_r8(engine + StageWarp::kStateOffset) != StageWarp::kInStage ||
      core.mem_r8(engine + StageWarp::kSubStateOffset) == StageWarp::kPauseMenu) {
    return bit(Confirm) | bit(Back) | bit(Pause);
  }
  std::uint32_t shown = bit(DashJump) | bit(Jump) | bit(Attack) | bit(Dash) | bit(Pause);
  const std::uint32_t player = guest::kPlayerAddress;
  const bool zero = core.mem_r8(player + guest::PlayerOffsets::kCharacter) != 0;
  const bool carries = core.mem_r8(player + kBossWeapons) != 0;
  if (zero ? carries : core.mem_r8(player + kWeapon) != 0) {
    shown |= bit(SpecialWeapon);
  }
  if (!zero && carries) {
    shown |= bit(NextWeapon);
  }
  if (!zero && (core.mem_r8(player + kArmour) & kBodyPart) != 0 && core.mem_r8(player + kGigaEnergy) == kGigaFull) {
    shown |= bit(GigaAttack);
  }
  return shown;
}

EscapeStep escapeStep(Core &core) {
  const std::uint32_t engine = StageWarp::kEngine;
  if (core.mem_r8(engine + StageWarp::kStateOffset) != StageWarp::kInStage) {
    return {};
  }
  // Start closes the pause menu from every row.
  return core.mem_r8(engine + StageWarp::kSubStateOffset) == StageWarp::kPauseMenu ? EscapeStep::back(kButtonStart)
                                                                                   : EscapeStep::pause(kButtonStart);
}

} // namespace x4
