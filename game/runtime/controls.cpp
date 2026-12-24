#include "runtime/controls.h"

#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>

namespace x4 {
namespace {

using namespace psx::input;

// The game's own button map stays at retail's (game_options), so a button is always the action named here.
// A prompt shows the first action of its button that has a key; the prompts stand in menus, so Back comes before
// Special Weapon.
constexpr std::array kLayout{
    KeyBinding{"back", "Back", kButtonTriangle, {SDL_SCANCODE_BACKSPACE}, {}},
    KeyBinding{
        "jump", "Jump, Confirm", kButtonCross, {SDL_SCANCODE_SPACE, SDL_SCANCODE_K, SDL_SCANCODE_Z}, {kPadSouth}},
    KeyBinding{"attack", "Attack, Charge", kButtonSquare, {SDL_SCANCODE_J, SDL_SCANCODE_X}, {kPadWest}},
    KeyBinding{"dash",
               "Dash",
               kButtonCircle,
               {SDL_SCANCODE_LSHIFT, SDL_SCANCODE_L, SDL_SCANCODE_C},
               {kPadEast, kPadLeftTrigger}},
    KeyBinding{"special_weapon", "Special Weapon", kButtonTriangle, {SDL_SCANCODE_I, SDL_SCANCODE_V}, {kPadNorth}},
    KeyBinding{"giga_attack", "Giga Attack", kButtonR2, {SDL_SCANCODE_U, SDL_SCANCODE_F}, {kPadRightTrigger}},
    KeyBinding{"next_weapon", "Next Weapon", kButtonR1, {SDL_SCANCODE_E}, {kPadRightShoulder}},
    KeyBinding{"previous_weapon", "Previous Weapon", kButtonL1, {SDL_SCANCODE_Q}, {kPadLeftShoulder}},
    KeyBinding{"pause",
               "Pause, Skip",
               kButtonStart,
               {SDL_SCANCODE_RETURN, SDL_SCANCODE_P, SDL_SCANCODE_KP_ENTER},
               {kPadStart}},
};

// Jump and Attack side by side under the thumb, Dash and Special Weapon above them.
constexpr std::array kTouch{
    TouchButton{"jump", "jump", kButtonCross, TouchCorner::BottomRight, 1.0F, 1.1F, 1.5F},
    TouchButton{"attack", "fire", kButtonSquare, TouchCorner::BottomRight, 2.6F, 0.95F, 1.4F},
    TouchButton{"dash", "turbo", kButtonCircle, TouchCorner::BottomRight, 0.85F, 2.6F, 1.2F},
    TouchButton{"special_weapon", "powers", kButtonTriangle, TouchCorner::BottomRight, 2.2F, 2.35F, 1.1F},
    TouchButton{"next_weapon", "swap", kButtonR1, TouchCorner::BottomRight, 3.45F, 2.15F, 0.9F},
    TouchButton{"giga_attack", "power4", kButtonR2, TouchCorner::BottomRight, 4.0F, 0.75F, 0.95F},
    TouchButton{"pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
};

} // namespace

psx::input::KeyLayout keyLayout() {
  return kLayout;
}

psx::input::TouchLayout touchLayout() {
  return {.buttons = kTouch};
}

} // namespace x4
