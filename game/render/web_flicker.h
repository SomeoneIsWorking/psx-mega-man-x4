// web_flicker.h - the webs Web Spider lays, shown steadily instead of flashing every frame (issue 0071).
#pragma once

#include <cstdint>

class Core;

namespace x4::web_flicker {

// The animation frame to draw `object` with, whose own is `frame`. A laid web's loop shows one of three webs for one
// frame and nothing but its knots for the next; calmed, the dim and the bright web take slow turns, with nothing between
// and without the thick one.
std::uint8_t shownFrame(Core &core, std::uint32_t object, std::uint8_t frame);

} // namespace x4::web_flicker
