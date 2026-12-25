// SPDX-License-Identifier: AGPL-3.0-or-later
// sprite_data_fixes.h: slips in the disc's own sprite frames, put right where the object using them starts.
#pragma once

class Core;

namespace x4::sprite_data_fixes {

void registerOverrides(Core &core);

} // namespace x4::sprite_data_fixes
