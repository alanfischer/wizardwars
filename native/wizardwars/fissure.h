// The pyromancer's fissure. What it does is in fissure_impl.h.
#pragma once
#include <stdint.h>

#include "fissure_gen.h"
#include "projectiles.h"

namespace ww {

// A fissure, as godot/monsters/fissure.gd is in Godot: a crack in the air along its caster's aim.
struct rift : missile {
	static constexpr uint32_t burst_for = 0;
	fissure::rules<rift> mind;
	int32_t way[3] {}; // Q14

	void show_widening() {}
	void go_off(real damage, real radius);
};

using rift_rules = fissure::rules<rift>;

} // namespace ww
