// lives.h — Infinite Lives over X4's respawn, which takes the life and starts the game over below zero.
#pragma once

class Core;

namespace x4::lives {

void registerOverrides(Core &core);

} // namespace x4::lives
