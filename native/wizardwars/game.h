// Wizard Wars on the native builds: a duel of two Fire Wizards (duel.h) on one map, on lite-godot's
// frame loop (loop.h) and platform.h alone.
#pragma once
#include <stdint.h>

#include "duel.h"
#include "loop.h"

namespace game {

// The map, and the duel from its start. False if its blob is rejected.
bool init(const loop::level & map);
const duel::arena & arena();
// Called after each tick of the world, for a check to time it; null for none.
extern void (*after_tick)();

} // namespace game
