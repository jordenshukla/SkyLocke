// The Extras page's cheats (settings_pages.cpp), done each frame from where_hook.cpp's hook of the
// game's per-frame state update.

#pragma once

#include <cstdint>
#include <optional>

namespace ssarecomp {

// Called at the start of the game's per-frame update while it plays (game state 2).
void ApplyExtras(uint8_t* base);

// Nuzlocke (run_nuzlocke): the first player (guest user index) whose Skylander is out of health
// right now, as the per-frame health watch saw it; nothing when no one is or the Nuzlocke is off.
// Any thread.
std::optional<uint32_t> PlayerOutOfHealth();

}  // namespace ssarecomp
